#include "../include/visitor.h"
#include "../include/scope.h"
#include "../include/value.h"
#include "../include/module.h"

#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>

#include "../ctools/memory_handling.h"
#include "../ctools/error_handling.h"
#include "../ctools/string_handling.h"

/*
 * Recursively creates a construct with default values for its fields.
 * Detects cyclic field definitions and limits nesting depth.
 */

value_T* visitorCreateDefaultConstruct(visitor_T* visitor, scope_T* scope, ast_T* definition, const char** typeStack, size_t depth) {
    
    // Prevent infinite recursion from cyclic construct fields.
    if (depth >= 64) {
        visitorReportDiagnostic(visitor, definition, "E2012", "Construct nesting exceeds the maximum depth of 64.");
        return (void*)0;
    }

    const char* name = definition->constructDefinitionName;

    for (size_t i = 0; i < depth; ++i) {
        if (strcmp(typeStack[i], name) == 0) {
            visitorReportDiagnostic(visitor, definition, "E2013", "Recursive construct field type detected.");
            return (void*)0;
        }
    }

    typeStack[depth] = name;

    value_T* instance = valueInitConstruct(name);
    
    if (!instance) {
		visitorReportDiagnostic(visitor, definition, "E2015", "Failed to allocated construct instance.");
		return (void*)0;
	}

    for (size_t i = 0; i < definition->constructDefinitionFieldsSize; ++i) {

        char* fieldName = definition->constructDefinitionFields[i];
        char* fieldType = definition->constructDefinitionFieldTypes[i];

        value_T* fieldValue = (void*)0;
        bool nestedConstruct = false;

        if (strcmp(fieldType, "int") == 0) {
            fieldValue = valueInitInt(0);
        }
        else if (strcmp(fieldType, "float") == 0) {
            fieldValue = valueInitFloat(0.0);
        }
        else if (strcmp(fieldType, "string") == 0) {
            fieldValue = valueInitString("");
        }
        else if (strcmp(fieldType, "auto") == 0) {
            fieldValue = valueInit(VALUE_NULL);
        }
		else {
			nativeType_T* nativeType = moduleRegistryGetNativeType(visitor->modules, fieldType);

			if (nativeType != nullptr) {
				void* defaultData = Memory_alloc_zero(char, nativeType->size);

				if (defaultData != nullptr) {
					fieldValue = valueInitNative(nativeType, defaultData);
					Memory_free(defaultData);
				}
			} else {
				ast_T* nestedDefinition = moduleRegistryGetConstructDefinition(visitor->modules, scope, fieldType);

				if (!nestedDefinition) {
					visitorReportDiagnostic(visitor, definition, "E2014", "Unknown construct field type.");
					valueFree(instance);
					return nullptr;
				}

				nestedConstruct = true;

				fieldValue = visitorCreateDefaultConstruct(
					visitor,
					scope,
					nestedDefinition,
					typeStack,
					depth + 1
				);
			}
		}

        if (!fieldValue) {
            if (!nestedConstruct) {
                visitorReportDiagnostic(visitor, definition, "E2015", "Failed to allocate a default field value.");
            }

            valueFree(instance);
            return (void*)0;
        }

        // Store every initialized field, regardless of its type.
        valueConstructSetField(instance, fieldName, fieldValue);
    }

    return instance;
}

/*
 * Creates a construct instance, initializes its default fields, and
 * applies the explicitly provided field initializers.
 */

value_T* visitorVisitDaraConstruct(visitor_T* visitor, ast_T* node) {
    ast_T* definition = moduleRegistryGetConstructDefinition(visitor->modules, node->scope, node->typeConstructorName);

    if (!definition) {
        visitorReportDiagnostic(visitor, node, "E2016", "Undefined construct.");
        return (void*)0;
    }

	const char* typeStack[64] = {0};

	value_T* instance = visitorCreateDefaultConstruct(visitor, node->scope, definition, typeStack, 0);
	
	if (!instance) { return (void*)0; }
	
	free(instance->constructValue.name);

	instance->constructValue.name = calloc(strlen(node->typeConstructorName) + 1, sizeof(char));

	if (!instance->constructValue.name) {
		visitorReportDiagnostic(visitor, node, "E2019", "Failed to allocate instance name.");
		valueFree(instance);
		return (void*)0;
	}

	strcpy(instance->constructValue.name, node->typeConstructorName);

    // Apply the explicitly provided initializers.
    for (size_t i = 0; i < node->typeConstructorFieldsSize; ++i) {
        char* fieldName = node->typeConstructorFieldNames[i];
        ast_T* fieldExpression = node->typeConstructorFieldValues[i];
        
		// Reject duplicate initializers.
		for (size_t j = 0; j < i; ++j) {
			if (strcmp(node->typeConstructorFieldNames[j], fieldName) == 0) {
				visitorReportDiagnostic(visitor, node, "E2017", "Duplicate field initializer in construct instantiation.");
				valueFree(instance);
				return (void*)0;
			}
		}

        // Make sure the field exists and find its declared type.
        size_t fieldIndex = 0;

        while (fieldIndex < definition->constructDefinitionFieldsSize && strcmp(definition->constructDefinitionFields[fieldIndex], fieldName) != 0) {
            ++fieldIndex;
        }

        if (fieldIndex == definition->constructDefinitionFieldsSize) {
            visitorReportDiagnostic(visitor, node, "E2010", "Construct does not contain the requested field.");
            valueFree(instance);
            return (void*)0;
        }

        char* declaredType = definition->constructDefinitionFieldTypes[fieldIndex];

        // Evaluate the initializer expression.
        value_T* fieldValue = visitorVisit(visitor, fieldExpression);

        if (!fieldValue) {
            valueFree(instance);
            return (void*)0;
        }

        // Enforce the declared field type.
        bool typeMatches = true;
        
        if (strcmp(declaredType, "auto") == 0) {
			typeMatches = true;
		}
		else if (strcmp(declaredType, "int") == 0) {
			typeMatches = fieldValue->type == VALUE_INT;
		}
		else if (strcmp(declaredType, "float") == 0) {
			typeMatches = fieldValue->type == VALUE_FLOAT;
		}
		else if (strcmp(declaredType, "string") == 0) {
			typeMatches = fieldValue->type == VALUE_STRING;
		}
		else if (fieldValue->type == VALUE_NATIVE) {
			typeMatches = fieldValue->nativeValue.type != nullptr && strcmp(fieldValue->nativeValue.type->name, declaredType) == 0;
		}
		else {
			typeMatches = fieldValue->type == VALUE_CONSTRUCT &&  fieldValue->constructValue.name &&  strcmp(fieldValue->constructValue.name, declaredType) == 0;
		}

		if (!typeMatches) {
			visitorReportDiagnostic(visitor, node, "E2018", "Field initializer has a value incompatible with its declared type.");
			valueFree(fieldValue);
			valueFree(instance);
			return (void*)0;
		}

        // valueConstructSetField takes ownership of fieldValue.
        valueConstructSetField(instance, fieldName, fieldValue);
    }

    return instance;
}
