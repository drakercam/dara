#include "include/ast.h"
#include "include/scope.h"

#include "ctools/error_handling.h"
#include "ctools/string_handling.h"
#include "ctools/memory_handling.h"

#include <stdlib.h>
#include <stddef.h>

ast_T* astInit(int type) {
	ast_T* ast = Memory_new_zero(ast_T);
	ast->type = type;
	
	ast->scope = nullptr;
	
	// AST_VARIABLE_DEFINITION
	ast->variableDefinitionType = nullptr;
	ast->variableDefinitionVariableName = nullptr;
	ast->variableDefinitionValue = nullptr;
	ast->variableDefinitionIsReference = false;
	ast->variableDefinitionIsConstant = false;
	
	// AST_FUNCTION_DEFINITION
	ast->functionDefinitionBody = nullptr;
	ast->functionDefinitionName = nullptr;
	ast->functionDefinitionArgs = nullptr;
	ast->functionDefinitionArgsSize = 0;
	ast->functionDefinitionReturnType = nullptr;
	
	// AST_CONSTRUCT_DEFINITION
	ast->constructDefinitionName = nullptr;
	ast->constructDefinitionFields = nullptr;
	ast->constructDefinitionFieldsSize = 0;
	ast->constructDefinitionFieldTypes = nullptr;
	ast->constructDefinitionMethods = nullptr;
	ast->constructDefinitionMethodsSize = 0;
	
	// AST_NAMESPACE_DEFINITION
	ast->namespaceDefinitionName = nullptr;
	ast->namespaceDefinitionScope = nullptr;
	ast->namespaceDefinitionBody = nullptr;
	
	// AST_VARIABLE
	ast->variableName = nullptr;
	
	// AST_FUNCTION_CALL
	ast->functionCallName = nullptr;
	ast->functionCallArguments = nullptr;
	ast->functionCallArgumentsSize = 0;
	
	// AST_TYPE_CONSTRUCTOR
	ast->typeConstructorName = nullptr;
	ast->typeConstructorArguments = nullptr;
	ast->typeConstructorArgumentsSize = 0;
	ast->typeConstructorFieldNames = nullptr;
	ast->typeConstructorFieldValues = nullptr;
	ast->typeConstructorFieldsSize = 0;
	ast->typeConstructorTypeArguments = nullptr;
	ast->typeConstructorTypeArgumentsSize = 0;
	
	// AST_METHOD_CALL
	ast->methodCallConstructName = nullptr;
    ast->methodCallName = nullptr;
    ast->methodCallArguments = nullptr;
    ast->methodCallArgumentsSize = 0;
	
	// AST_STRING
	ast->stringValue = nullptr;
	
	// AST_COMPOUND
	ast->compoundValue = nullptr;
	ast->compoundSize = 0;
	
	// AST_RETURN
	ast->returnValue = nullptr;
	
	// AST_CONSTRUCT_INSTANTIATION
	ast->constructInstantiationName = nullptr;
	ast->constructInstantiationFieldNames = nullptr;
	ast->constructInstantiationFieldValues = nullptr;
	ast->constructInstantiationFieldsSize = 0;
	
	// AST_MEMBER_ACCESS
	ast->memberAccessObject = nullptr;
	ast->memberAccessField = nullptr;
	
	// AST_IF_STATEMENT
	ast->ifCondition = nullptr;
	ast->ifBody = nullptr;
	ast->elseBody = nullptr;
	
	// AST_WHILE_LOOP
	ast->whileCondition = nullptr;
	ast->whileBody = nullptr;
	
	// AST_ASSIGNMENT
	ast->assignmentTarget = nullptr;
	ast->assignmentValue = nullptr;
	ast->assignmentOperator = 0;
	
	// AST_FOR_LOOP
	ast->forInitializer = nullptr;
	ast->forCondition = nullptr;
	ast->forUpdate = nullptr;
	ast->forBody = nullptr;
	ast->forScope = nullptr;
	
	return ast;
}

void astFree(ast_T* ast)
{
    if (ast == nullptr) return;

    switch (ast->type) {
        case AST_VARIABLE_DEFINITION:
			Memory_free(ast->variableDefinitionType);
            Memory_free(ast->variableDefinitionVariableName);
            astFree(ast->variableDefinitionValue);
            break;

        case AST_FUNCTION_DEFINITION:
            Memory_free(ast->functionDefinitionName);

            for (size_t i = 0; i < ast->functionDefinitionArgsSize; ++i)
                astFree(ast->functionDefinitionArgs[i]);

            Memory_free(ast->functionDefinitionArgs);

            astFree(ast->functionDefinitionBody);
            Memory_free(ast->functionDefinitionReturnType);
            break;
            
        case AST_CONSTRUCT_DEFINITION:
			Memory_free(ast->constructDefinitionName);

			for (size_t i = 0; i < ast->constructDefinitionFieldsSize; ++i) {
				if (ast->constructDefinitionFields != nullptr)
					Memory_free(ast->constructDefinitionFields[i]);

				if (ast->constructDefinitionFieldTypes != nullptr)
					Memory_free(ast->constructDefinitionFieldTypes[i]);
			}
			
			for (size_t i = 0; i < ast->constructDefinitionMethodsSize; ++i) {
				astFree(ast->constructDefinitionMethods[i]);
			}

			Memory_free(ast->constructDefinitionMethods);
	
            Memory_free(ast->constructDefinitionFields);
			Memory_free(ast->constructDefinitionFieldTypes);
            
			break;
			
		// AST_NAMESPACE_DEFINITION
		case AST_NAMESPACE_DEFINITION:
			Memory_free(ast->namespaceDefinitionName);
			astFree(ast->namespaceDefinitionBody);
			scopeFree(ast->namespaceDefinitionScope);
			break;

        case AST_VARIABLE:
            Memory_free(ast->variableName);
            break;

        case AST_FUNCTION_CALL:
            Memory_free(ast->functionCallName);

            for (size_t i = 0; i < ast->functionCallArgumentsSize; ++i)
                astFree(ast->functionCallArguments[i]);

            Memory_free(ast->functionCallArguments);
            break;
            
		case AST_METHOD_CALL:
			for (size_t i = 0; i < ast->methodCallArgumentsSize; ++i) {
				astFree(ast->methodCallArguments[i]);
			}
			
			Memory_free(ast->methodCallArguments);
			Memory_free(ast->methodCallName);
			Memory_free(ast->methodCallConstructName);
			
			break;

        case AST_STRING:
            Memory_free(ast->stringValue);
            break;

		case AST_NUMBER:
			break;
		
		case AST_BOOLEAN:
			break;

        case AST_COMPOUND:
            for (size_t i = 0; i < ast->compoundSize; ++i)
                astFree(ast->compoundValue[i]);

            Memory_free(ast->compoundValue);
            break;

		case AST_BINARY_OPERATION:
			astFree(ast->binaryOperationLeft);
			astFree(ast->binaryOperationRight);
			break;
			
		case AST_UNARY_OPERATION:
			astFree(ast->unaryOperationOperand);
			break;
			
		case AST_RETURN:
			astFree(ast->returnValue);
			break;
			
		case AST_CONSTRUCT_INSTANTIATION:
			Memory_free(ast->constructInstantiationName);

			for (size_t i = 0;
				 i < ast->constructInstantiationFieldsSize;
				 ++i) {
				free(ast->constructInstantiationFieldNames[i]);
				astFree(ast->constructInstantiationFieldValues[i]);
			}

			Memory_free(ast->constructInstantiationFieldNames);
			Memory_free(ast->constructInstantiationFieldValues);
			break;
			
		case AST_MEMBER_ACCESS:
			astFree(ast->memberAccessObject);
			Memory_free(ast->memberAccessField);
			break;
			
		case AST_IF_STATEMENT:
			astFree(ast->ifCondition);
			astFree(ast->ifBody);
			astFree(ast->elseBody);
			break;
			
		case AST_WHILE_LOOP:
			astFree(ast->whileCondition);
			astFree(ast->whileBody);
			break;
			
		case AST_ASSIGNMENT:
			astFree(ast->assignmentTarget);
			astFree(ast->assignmentValue);
			break;
			
		case AST_FOR_LOOP:
			astFree(ast->forInitializer);
			astFree(ast->forCondition);
			astFree(ast->forUpdate);
			astFree(ast->forBody);
			scopeFree(ast->forScope);
			break;
			
		case AST_TYPE_CONSTRUCTOR:
			Memory_free(ast->typeConstructorName);

			for (size_t i = 0; i < ast->typeConstructorArgumentsSize; ++i) {
				astFree(ast->typeConstructorArguments[i]);
			}

			Memory_free(ast->typeConstructorArguments);

			for (size_t i = 0; i < ast->typeConstructorFieldsSize; ++i) {
				Memory_free(ast->typeConstructorFieldNames[i]);
				astFree(ast->typeConstructorFieldValues[i]);
			}

			Memory_free(ast->typeConstructorFieldNames);
			Memory_free(ast->typeConstructorFieldValues);

			for (size_t i = 0; i < ast->typeConstructorTypeArgumentsSize; ++i) {
				Memory_free(ast->typeConstructorTypeArguments[i]);
			}

			Memory_free(ast->typeConstructorTypeArguments);
			break;

        case AST_NOOP:
            break;
    }

    Memory_free(ast);
}

void astFreeVariableDefinition(ast_T* ast) {
	if (ast == nullptr) {
		return;
	}
	
	Memory_free(ast->variableDefinitionVariableName);
	Memory_free(ast);
}
