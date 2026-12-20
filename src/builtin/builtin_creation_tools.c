
#include "../include/builtin_creation_tools.h"
#include "../include/scope.h"
#include "../include/ast.h"

#include "../ctools/error_handling.h"

/*
 * Resolves the variable that owns an assignment target.
 * Member access recursively follows the object until it reaches a variable.
 */
static variable_T* builtinArgumentGetRootVariable(ast_T* node) {
	if (node == nullptr) {
		return nullptr;
	}

	if (node->type == AST_VARIABLE) {
		return scopeGetVariable(node->scope, node->variableName);
	}

	if (node->type == AST_MEMBER_ACCESS) {
		return builtinArgumentGetRootVariable(node->memberAccessObject);
	}

	return nullptr;
}

/*
 * Checks whether a builtin received the expected number of arguments.
 */
bool builtinArgumentsRequireCount(visitor_T* visitor, ast_T** args, int argsSize, int expected, const char* code, const char* message) {
	if (argsSize == expected) {
		return true;
	}

	visitorReportDiagnostic(visitor, argsSize > 0 ? args[0] : nullptr, code, message);

	return false;
}

/*
 * Gets a read-only argument.
 * Variables are borrowed; expressions and member accesses are
 * evaluated and returned as owned temporary values.
 */
value_T* builtinArgumentGetReadOnly(visitor_T* visitor, ast_T* node, bool* owned) {
	IF_NULLPTR_RETURN_RESULT(owned, "Argument ownership pointer is nullptr.", nullptr);
	IF_NULLPTR_RETURN_RESULT(node, "Argument node is nullptr.", nullptr);

	*owned = false;

	if (node->type == AST_VARIABLE) {
		return visitorGetAssignmentTargetValue(visitor, node);
	}

	value_T* value = visitorVisit(visitor, node);
	*owned = true;

	return value;
}

/*
 * Gets an assignable argument without creating a temporary copy.
 * Constant variables cannot be used as mutable arguments.
 */
value_T* builtinArgumentGetMutable(visitor_T* visitor, ast_T* node, const char* invalidCode, const char* invalidMessage, const char* constCode, const char* constMessage) {
	if (node == nullptr || (node->type != AST_VARIABLE && node->type != AST_MEMBER_ACCESS)) {
		visitorReportDiagnostic(visitor, node, invalidCode, invalidMessage);
		return nullptr;
	}

	variable_T* rootVariable = builtinArgumentGetRootVariable(node);

	if (rootVariable != nullptr && rootVariable->isReadOnly) {
		visitorReportDiagnostic(visitor, node, constCode, constMessage);
		return nullptr;
	}

	return visitorGetAssignmentTargetValue(visitor, node);
}

/*
 * Frees an argument only when it is an owned temporary.
 */
void builtinArgumentRelease(value_T* value, bool owned) {
	if (owned) {
		valueFree(value);
	}
}

/*
 * Frees a collection of arguments according to their ownership.
 */
void builtinArgumentsRelease(value_T** values, bool* owned, int valuesSize) {
	if (values == nullptr || owned == nullptr) {
		return;
	}

	for (int i = 0; i < valuesSize; ++i) {
		builtinArgumentRelease(values[i], owned[i]);
	}
}

/*
 * Checks whether an evaluated argument has the expected runtime type.
 */
bool builtinArgumentRequireType(visitor_T* visitor, ast_T* node, const value_T* value, int expectedType, const char* code, const char* message) {
	if (value == nullptr) {
		return false;
	}

	if (value->type == expectedType) {
		return true;
	}

	visitorReportDiagnostic(visitor, node, code, message);
	return false;
}

/*
 * Checks whether an evaluated argument has the expected native type.
 */
bool builtinArgumentRequireNativeType(visitor_T* visitor, ast_T* node, const value_T* value, const nativeType_T* expectedType, const char* code, const char* message) {
	if (value == nullptr) {
		return false;
	}

	if (value->type == VALUE_NATIVE && value->nativeValue.type == expectedType) {
		return true;
	}

	visitorReportDiagnostic(visitor, node, code, message);
	return false;
}
