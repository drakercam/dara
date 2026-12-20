
#include "../include/visitor.h"
#include "../include/scope.h"
#include "../include/value.h"
#include "../include/native_type.h"
#include "../include/token.h"
#include "../include/builtin_functions.h"
#include "../include/module.h"

#include "../ctools/memory_handling.h"
#include "../ctools/string_handling.h"
#include "../ctools/error_handling.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>


/*
 * Creates the default value for a variable with no initializer.
 */
static value_T* visitorCreateDefaultValue(const char* typeName) {
	if (String_compare(typeName, "int")) {
		return valueInitInt(0);
	}

	if (String_compare(typeName, "float")) {
		return valueInitFloat(0.0);
	}

	if (String_compare(typeName, "string")) {
		return valueInitString("");
	}

	return nullptr;
}

/*
 * Evaluates a variable definition, checks its declared type, and
 * registers the variable in its scope.
 */

value_T* visitorVisitVariableDefinition(visitor_T* visitor, ast_T* node) {
	if (node->variableDefinitionValue == nullptr) {
		if (String_compare(node->variableDefinitionType, "auto")) {
			char message[256];

			snprintf(message, sizeof(message), "Cannot infer the type of variable '%s' without an initializer.", node->variableDefinitionVariableName);

			visitorReportDiagnostic(visitor, node, "E2001", message);
			exit(EXIT_FAILURE);
		}
	}

	value_T* value;

	if (node->variableDefinitionValue != nullptr) {
		value = visitorVisit(visitor, node->variableDefinitionValue);
	} else {
		value = visitorCreateDefaultValue(node->variableDefinitionType);
	}

	IF_NULLPTR_RETURN_RESULT(value, "Failed to create variable value.", nullptr);

	char* declaredType = node->variableDefinitionType;
	bool typeMatches = true;

	if (String_compare(declaredType, "int")) {
		typeMatches = value->type == VALUE_INT;
	}

	else if (String_compare(declaredType, "float")) {
		typeMatches = value->type == VALUE_FLOAT;
	}

	else if (String_compare(declaredType, "string")) {
		typeMatches = value->type == VALUE_STRING;
	}

	else if (String_compare(declaredType, "boolean")) {
		typeMatches = value->type == VALUE_BOOLEAN;
	}

	else if (String_compare(declaredType, "auto")) {
		typeMatches = true;
	}

	else if (String_compare(declaredType, "construct")) {
		typeMatches = value->type == VALUE_CONSTRUCT;
	}

	else if (value->type == VALUE_NATIVE) {
		typeMatches = value->nativeValue.type != nullptr && String_compare(value->nativeValue.type->name, declaredType);
	}

	else {
		ast_T* constructDefinition = scopeGetQualifiedConstructDefinition(node->scope, declaredType);

		if (constructDefinition == nullptr) {
			visitorReportDiagnostic(visitor, node, "E2021", "Unknown variable type.");
			valueFree(value);
			return nullptr;
		}

		typeMatches = value->type == VALUE_CONSTRUCT && String_compare(value->constructValue.name, declaredType);
	}

	if (!typeMatches) {
		visitorReportDiagnostic(visitor, node, "E2020", "Variable initializer does not match declared type.");
		valueFree(value);
		return nullptr;
	}

	if (node->variableDefinitionIsConstant) {
		scopeAddConstant(node->scope, node->variableDefinitionVariableName, value);
	} else {
		scopeAddVariable(node->scope, node->variableDefinitionVariableName, value);
	}

	return nullptr;
}

/*
 * Retrieves a copy of the value associated with a variable.
 */

value_T* visitorVisitVariable(visitor_T* visitor, ast_T* node) {
	variable_T* var = scopeGetVariable(node->scope, node->variableName);

	if (var) {
		return valueCopy(var->value);
	}

	char message[256];

	snprintf(message, sizeof(message), "Undefined variable '%s'.", node->variableName);

	visitorReportDiagnostic(visitor, node, "E2002", message);
	return nullptr;
}

/*
 * Resolves the root variable of an assignment target.
 * For member access, recursively follows the object until
 * reaching the variable that owns the construct.
 */
static variable_T* visitorGetAssignmentRootVariable(ast_T* target) {
	if (!target) {
		return nullptr;
	}

	if (target->type == AST_VARIABLE) {
		return scopeGetVariable(target->scope, target->variableName);
	}

	if (target->type == AST_MEMBER_ACCESS) {
		return visitorGetAssignmentRootVariable(target->memberAccessObject);
	}

	return nullptr;
}

/*
 * Evaluates an assignment, checks type compatibility, and updates
 * the target variable or construct field.
 */

value_T* visitorVisitAssignment(visitor_T* visitor, ast_T* node) {
	ast_T* target = node->assignmentTarget;

	value_T* oldValue = nullptr;
	value_T* nativeObject = nullptr;
	const nativeType_T* nativeType = nullptr;
	bool oldValueOwned = false;

	// Resolve the target before evaluating the RHS.
	if (target->type == AST_MEMBER_ACCESS) {
		nativeObject = visitorGetAssignmentTargetValue(visitor, target->memberAccessObject);

		IF_NULLPTR_RETURN_RESULT(nativeObject, "Assignment object is nullptr.", nullptr);

		if (nativeObject->type == VALUE_CONSTRUCT) {
			oldValue = valueConstructGetField(nativeObject, target->memberAccessField);
		}
		else if (nativeObject->type == VALUE_NATIVE) {
			nativeType = nativeObject->nativeValue.type;

			if (nativeType && nativeType->getField && nativeType->setField) {
				oldValue = nativeType->getField(nativeObject->nativeValue.data, target->memberAccessField);
				oldValueOwned = true;
			}
		}
		else {
			visitorReportDiagnostic(visitor, target, "E2009", "Cannot assign a field on a value that is not a construct or native type.");
		}

		if (!oldValue) {
			if (nativeObject->type == VALUE_CONSTRUCT || nativeObject->type == VALUE_NATIVE) {
				visitorReportDiagnostic(visitor, target, "E2010", "Value does not contain the requested field or does not support field assignment.");
			}

			return nullptr;
		}
	}
	else if (target->type == AST_VARIABLE) {
		oldValue = visitorGetAssignmentTargetValue(visitor, target);

		IF_NULLPTR_RETURN_RESULT(oldValue, "Assignment target is nullptr.", nullptr);
	}
	else {
		visitorReportDiagnostic(visitor, node, "E2025", "Invalid assignment target.");
		return nullptr;
	}

	// A constant variable and all of its fields are immutable.
	variable_T* rootVariable = visitorGetAssignmentRootVariable(target);

	if (rootVariable && rootVariable->isReadOnly) {
		visitorReportDiagnostic(visitor, node, "E2050", "Cannot assign to a constant variable.");

		if (oldValueOwned) {
			valueFree(oldValue);
		}

		return nullptr;
	}

	// Evaluate the right-hand side.
	value_T* newValue = visitorVisit(visitor, node->assignmentValue);

	if (!newValue) {
		if (oldValueOwned) {
			valueFree(oldValue);
		}

		return nullptr;
	}

	// Compound assignment combines the existing target value with
	// the evaluated right-hand value.
	if (node->assignmentOperator == TOKEN_PLUS_EQUAL || node->assignmentOperator == TOKEN_MINUS_EQUAL) {
		if (oldValue->type != newValue->type || (oldValue->type != VALUE_INT && oldValue->type != VALUE_FLOAT)) {
			visitorReportDiagnostic(visitor, node, "E2022", "Compound assignment requires matching numeric types.");
			valueFree(newValue);

			if (oldValueOwned) {
				valueFree(oldValue);
			}

			return nullptr;
		}

		if (oldValue->type == VALUE_INT) {
			int64_t result;

			if (node->assignmentOperator == TOKEN_PLUS_EQUAL) {
				result = oldValue->intValue + newValue->intValue;
			} else {
				result = oldValue->intValue - newValue->intValue;
			}

			valueFree(newValue);
			newValue = valueInitInt(result);
		} else {
			double result;

			if (node->assignmentOperator == TOKEN_PLUS_EQUAL) {
				result = oldValue->floatValue + newValue->floatValue;
			} else {
				result = oldValue->floatValue - newValue->floatValue;
			}

			valueFree(newValue);
			newValue = valueInitFloat(result);
		}

		if (!newValue) {
			visitorReportDiagnostic(visitor, node, "E2015", "Failed to allocate compound assignment result.");

			if (oldValueOwned) {
				valueFree(oldValue);
			}

			return nullptr;
		}
	}

	// Validate the resulting value type.
	if (oldValue->type != VALUE_NULL && oldValue->type != newValue->type) {
		visitorReportDiagnostic(visitor, node, "E2023", "Cannot assign a value of a different type.");
		valueFree(newValue);

		if (oldValueOwned) {
			valueFree(oldValue);
		}

		return nullptr;
	}

	// A construct variable or field must retain its construct type.
	if (oldValue->type == VALUE_CONSTRUCT && !String_compare(oldValue->constructValue.name, newValue->constructValue.name)) {
		visitorReportDiagnostic(visitor, node, "E2024", "Cannot assign a value of a different construct type.");
		valueFree(newValue);

		if (oldValueOwned) {
			valueFree(oldValue);
		}

		return nullptr;
	}

	// Update the actual target.
	if (target->type == AST_VARIABLE) {
		variable_T* variable = scopeGetVariable(target->scope, target->variableName);

		if (!variable) {
			valueFree(newValue);

			if (oldValueOwned) {
				valueFree(oldValue);
			}

			return nullptr;
		}

		if (variable->ownsValue) {
			// Ordinary variable: replace its owned value.
			valueFree(variable->value);
			variable->value = newValue;
		} else {
			// Reference parameter: preserve the referenced address.
			valueReplace(variable->value, newValue);
		}
	}
	else if (nativeObject->type == VALUE_CONSTRUCT) {
		// valueConstructSetField takes ownership of newValue.
		valueConstructSetField(nativeObject, target->memberAccessField, newValue);
	}
	else {
		// Native setters do not take ownership of newValue.
		if (!nativeType->setField(nativeObject->nativeValue.data, target->memberAccessField, newValue)) {
			visitorReportDiagnostic(visitor, node, "E2026", "Native type rejected the field assignment.");
			valueFree(newValue);

			if (oldValueOwned) {
				valueFree(oldValue);
			}

			return nullptr;
		}

		valueFree(newValue);
	}

	if (oldValueOwned) {
		valueFree(oldValue);
	}

	return valueInit(VALUE_NULL);
}

/*
 * Resolves a variable or construct field to its actual stored value.
 * Used by assignment and reference parameters.
 */

value_T* visitorGetAssignmentTargetValue(visitor_T* visitor, ast_T* target) {
	IF_NULLPTR_RETURN_RESULT(target, "Assignment target is nullptr.", nullptr);

	if (target->type == AST_VARIABLE) {
		variable_T* variable = scopeGetVariable(target->scope, target->variableName);

		if (!variable) {
			char message[256];

			snprintf(message, sizeof(message), "Undefined variable '%s'.", target->variableName);

			visitorReportDiagnostic(visitor, target, "E2002", message);
			return nullptr;
		}

		return variable->value;
	}

	if (target->type == AST_MEMBER_ACCESS) {
		// Resolve the actual stored object, not a copy.
		value_T* object = visitorGetAssignmentTargetValue(visitor, target->memberAccessObject);

		IF_NULLPTR_RETURN_RESULT(object, "Assignment object is nullptr.", nullptr);

		if (object->type != VALUE_CONSTRUCT) {
			visitorReportDiagnostic(visitor, target, "E2009", "Cannot access a field on a value that is not a construct.");
			return nullptr;
		}

		value_T* field = valueConstructGetField(object, target->memberAccessField);

		if (!field) {
			visitorReportDiagnostic(visitor, target, "E2010", "Construct does not contain the requested field.");
			return nullptr;
		}

		return field;
	}

	visitorReportDiagnostic(visitor, target, "E2025", "Invalid target assignment.");
	return nullptr;
}
