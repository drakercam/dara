#include "../include/visitor.h"
#include "../include/scope.h"
#include "../include/module.h"
#include "../include/native_type.h"
#include "../include/array.h"

#include <stdlib.h>
#include <limits.h>
#include <stdint.h>
#include <stddef.h>

#include "../ctools/memory_handling.h"
#include "../ctools/error_handling.h"
#include "../ctools/string_handling.h"

/*
 * Creates an array with a specified capacity and element type.
 */
value_T* visitorConstructNativeArray(visitor_T* visitor, const ast_T* node) {
    size_t capacity = 1;

    // Evaluate the optional capacity expression.
    if (node->typeConstructorArgumentsSize > 0) {
		value_T* capacityValue = visitorVisit(visitor, node->typeConstructorArguments[0]);

        if (capacityValue == (void*)0 || capacityValue->type != VALUE_INT) {
            visitorReportDiagnostic(visitor, node, "E2049", "Array capacity must be a positive integer.");

            valueFree(capacityValue);
            return (void*)0;
        }

        if (capacityValue->intValue <= 0) {
            visitorReportDiagnostic(visitor, node, "E2049", "Array capacity must be a positive integer.");

            valueFree(capacityValue);
            return (void*)0;
        }

        capacity = (size_t)capacityValue->intValue;
        valueFree(capacityValue);
    }

    if (node->typeConstructorTypeArgumentsSize != 1) {
		visitorReportDiagnostic(visitor, node, "E2057", "Array requires exactly one element type argument.");
		return nullptr;
	}

	const char* elementTypeName = node->typeConstructorTypeArguments[0];
    int elementType;

    if (strcmp(elementTypeName, "auto") == 0) {
        // VALUE_NULL is the placeholder for an unconstrained element type.
        elementType = VALUE_NULL;
    } else if (strcmp(elementTypeName, "int") == 0) {
        elementType = VALUE_INT;
    } else if (strcmp(elementTypeName, "float") == 0) {
        elementType = VALUE_FLOAT;
    } else if (strcmp(elementTypeName, "string") == 0) {
        elementType = VALUE_STRING;
    } else if (strcmp(elementTypeName, "boolean") == 0) {
        elementType = VALUE_BOOLEAN;
	} else if (strcmp(elementTypeName, "construct") == 0) {
		elementType = VALUE_CONSTRUCT;
    } else {
		
		ast_T* constructDefinition = moduleRegistryGetConstructDefinition(visitor->modules, node->scope, elementTypeName);
		
		if (!constructDefinition) {
			visitorReportDiagnostic(visitor, node, "E2003", "Unsupported array element type.");
			return (void*)0;
		}
		
		elementType = VALUE_CONSTRUCT;
    }

    array_T* array = calloc(1, sizeof(array_T));

    if (array == (void*)0) {
        visitorReportDiagnostic(visitor, node, "E2004","Failed to allocate array.");

        return (void*)0;
    }

    array->elements = calloc(capacity, sizeof(value_T*));

    if (array->elements == (void*)0) {
        free(array);

        visitorReportDiagnostic(visitor, node, "E2004", "Failed to allocate array elements.");

        return (void*)0;
    }

    array->elementTypeName = calloc(strlen(elementTypeName) + 1, sizeof(char));

    if (array->elementTypeName == (void*)0) {
        free(array->elements);
        free(array);

        visitorReportDiagnostic(visitor, node, "E2004", "Failed to allocate array element type.");

        return (void*)0;
    }

    strcpy(array->elementTypeName, elementTypeName);

    array->size = 0;
    array->capacity = capacity;
    array->elementType = elementType;

    nativeType_T* nativeType = moduleRegistryGetNativeType(visitor->modules, "std:array");
	value_T* result = valueInitNative(nativeType, array);

	arrayFree(array);

	return result;
	}
