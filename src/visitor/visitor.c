#include "../include/visitor.h"
#include "../include/scope.h"
#include "../include/value.h"
#include "../include/token.h"
#include "../include/builtin_functions.h"
#include "../include/diagnostic.h"
#include "../include/profiler.h"
#include "../include/module.h"

#include "../ctools/memory_handling.h"
#include "../ctools/error_handling.h"
#include "../ctools/string_handling.h"

#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>

visitor_T* visitorInit() {
	visitor_T* visitor = Memory_new_zero(visitor_T);
	return visitor;
}

void visitorFree(visitor_T* visitor) {
	if (visitor == nullptr) {
		return;
	}
	
	Memory_free(visitor);
}

value_T* visitorVisit(visitor_T* visitor, ast_T* node) {
	
	if (!node) {
		return nullptr;
	}
	
	 PROFILE_AST_VISIT(node->type);
		
	switch(node->type) {
		
		case AST_VARIABLE_DEFINITION:
			return visitorVisitVariableDefinition(visitor, node);
			break;
		
		case AST_FUNCTION_DEFINITION:
			return visitorVisitFunctionDefinition(visitor, node);
			break;
			
		case AST_CONSTRUCT_DEFINITION:
			return (void*)0;
			break;
			
		case AST_NAMESPACE_DEFINITION:
			return visitorVisitNamespaceDefinition(visitor, node);
			break;
			
		case AST_CONSTRUCT_INSTANTIATION:
			return visitorVisitDaraConstruct(visitor, node);
			break;
			
		case AST_TYPE_CONSTRUCTOR: {
			nativeType_T* nativeType = moduleRegistryGetNativeType(visitor->modules, node->typeConstructorName);

			if (nativeType != nullptr) {
				if (nativeType->construct != nullptr) {
					return nativeType->construct(visitor, node);
				}

				return valueInitNative(nativeType, nullptr);
			}

			return visitorVisitDaraConstruct(visitor, node);
		}
		
		case AST_VARIABLE:
			return visitorVisitVariable(visitor, node);
			break;
			
		case AST_FUNCTION_CALL:
			return visitorVisitFunctionCall(visitor, node);
			break;
			
		case AST_METHOD_CALL:
			return visitorVisitMethodCall(visitor, node);
			
		case AST_STRING:
			return visitorVisitString(visitor, node);
			break;
			
		case AST_NUMBER:
			return visitorVisitNumber(visitor, node);
			break;
			
		case AST_BOOLEAN:
			return visitorVisitBoolean(visitor, node);
			break;
			
		case AST_COMPOUND:
			return visitorVisitCompound(visitor, node);
			break;
			
		case AST_IF_STATEMENT:
			return visitorVisitIfStatement(visitor, node);
			break;
			
		case AST_WHILE_LOOP:
			return visitorVisitWhileLoop(visitor, node);
			break;
			
		case AST_FOR_LOOP:
			return visitorVisitForLoop(visitor, node);
			break;
			
		case AST_ASSIGNMENT:
			return visitorVisitAssignment(visitor, node);
			break;
			
		case AST_BINARY_OPERATION:
			return visitorVisitBinaryOperation(visitor, node);
			break;
			
		case AST_UNARY_OPERATION:
			return visitorVisitUnaryOperation(visitor, node);
			break;
			
		case AST_RETURN:
			return visitorVisitReturn(visitor, node);
			break;
			
		case AST_MEMBER_ACCESS: {
			value_T* object = visitorVisit(visitor, node->memberAccessObject);

			IF_NULLPTR_RETURN_RESULT(object, "Object is nullptr.", nullptr);

			value_T* field = nullptr;

			if (object->type == VALUE_CONSTRUCT) {
				field = valueConstructGetField(
					object,
					node->memberAccessField
				);

				if (field != nullptr) {
					field = valueCopy(field);
				}
			}
			else if (object->type == VALUE_NATIVE) {
				nativeType_T* nativeType = (nativeType_T*)object->nativeValue.type;

				if (nativeType != nullptr && nativeType->getField != nullptr) {
					field = nativeType->getField(
						object->nativeValue.data,
						node->memberAccessField
					);
				}
			}
			else {
				visitorReportDiagnostic(visitor, node, "E2009", "Cannot access a field on a value that is not a construct or native type.");
			}

			if (field == nullptr) {
				if (object->type == VALUE_CONSTRUCT || object->type == VALUE_NATIVE) {
					visitorReportDiagnostic(visitor, node, "E2010", "Value does not contain the requested field.");
				}
				valueFree(object);
				return nullptr;
			}

			valueFree(object);

			return field;
		}
		
		case AST_NOOP:
			return nullptr;
			
		default:
			visitorReportDiagnostic(visitor, node, "E2011", "Unsupported or unknown AST node type.");
			return nullptr;
			
	}
	
	visitorReportDiagnostic(visitor, node, "E2011", "Unsupported or unknown AST node type.");
	return nullptr;
}

bool visitorArgumentMatchesType(ast_T* parameter, value_T* argument) {
	if (!parameter || !argument || !parameter->variableDefinitionType) {
		return false;
	}
	
    char* type = parameter->variableDefinitionType;

    if (String_compare(type, "auto")) {
        return true;
    }

    if (String_compare(type, "int")) {
        return argument->type == VALUE_INT;
    }

    if (String_compare(type, "float")) {
        return argument->type == VALUE_FLOAT;
    }

    if (String_compare(type, "string")) {
        return argument->type == VALUE_STRING;
    }
    
    if (argument->type == VALUE_NATIVE && argument->nativeValue.type != nullptr) {
		return String_compare(type, argument->nativeValue.type->name);
	}
	
	if (String_compare(type, "bool")) {
		return argument->type == VALUE_BOOLEAN;
	}

    // A non-builtin type should match a construct's name.
    if (argument->type == VALUE_CONSTRUCT) {
        return String_compare(type, argument->constructValue.name);
    }

    return false;
}

void visitorReportDiagnostic(visitor_T* visitor, const ast_T* node, const char* code, const char* message) {
	sourceLocation_T location = {0};

	if (node) {
		location = node->location;
	}

	diagnostic_T* diagnostic = diagnosticInit(DIAGNOSTIC_RUNTIME, code, message, location);
	
	IF_NULLPTR_EXIT(diagnostic, "Failed to allocate diagnostic.", 1);

	diagnosticPrint(diagnostic, visitor->fileName);
	diagnosticFree(diagnostic);
}
