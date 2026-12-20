#include "../include/parser.h"

#include <stdlib.h>
#include <stdio.h>
#include <stddef.h>

#include "../ctools/string_handling.h"
#include "../ctools/memory_handling.h"
#include "../ctools/error_handling.h"

/*
 * Parses a function definition, including its parameters, return
 * type, and body.
 *
 * Parameters:
 *   parser - Parser containing the current token stream.
 *   scope  - Scope in which the function is defined.
 *
 * Returns:
 *   The AST node representing the function definition.
 *
 * Terminates the program if the definition is invalid or an
 * allocation fails.
 */

ast_T* parserParseFunctionDefinition(parser_T* parser, scope_T* scope) {
	ast_T* ast = astInit(AST_FUNCTION_DEFINITION);
	
	parserEat(parser, TOKEN_ID);	// func keyword
	
	char* functionName = parser->currentToken->value;
	ast->functionDefinitionName = Memory_alloc_zero(char, String_length(functionName) + 1);
	String_copy(ast->functionDefinitionName, functionName);
	
	parserEat(parser, TOKEN_ID);	// func name
	
	parserEat(parser, TOKEN_LEFTPAREN);

    // Parse function parameters.
    if (parser->currentToken->type != TOKEN_RIGHTPAREN) {
        while(true) {

            char* parameterType = nullptr;
            char* parameterName = nullptr;
            bool isReference = false;
            bool isConstant = false;
            
            // An optional const qualifier precedes the parameter type.
			if (String_compare(parser->currentToken->value, "const")) {
				isConstant = true;
				parserEat(parser, TOKEN_ID);
			}

			if (parser->currentToken->type != TOKEN_ID) {
				parserReportError(parser, "E1114", "Expected a parameter type.");
				astFree(ast);
				exit(1);
			}

            char* firstName = parser->currentToken->value;

            // Built-in and generic parameter types.
            if (String_compare(firstName, "int")  || String_compare(firstName, "float") || String_compare(firstName, "string") ||
				String_compare(firstName, "auto") || String_compare(firstName, "bool")  || String_compare(firstName, "var")) {
					
                const char* typeName = String_compare(firstName, "var") ? "auto" : firstName;
				
				parameterType = Memory_alloc_zero(char, String_length(typeName) + 1);

                if (parameterType != nullptr) { String_copy(parameterType, typeName); }

                parserEat(parser, TOKEN_ID);
            }
            else {
                // Construct types, including qualified names.
                parameterType = parserParseQualifiedConstructName(parser, scope);
            }

            if (parameterType == (void*)0) {
                LOG_ERROR("Failed to allocate function parameter type");
                astFree(ast);
                exit(1);
            }

            // An ampersand marks an explicit reference parameter.
            if (parser->currentToken->type == TOKEN_AMPERSAND) {
                isReference = true;
                parserEat(parser, TOKEN_AMPERSAND);
            }

            // Every parameter must have a type followed by a name.
            if (parser->currentToken->type != TOKEN_ID) {
                parserReportError(parser, "E1115", "Expected a parameter name after the type.");
				astFree(ast);
				exit(1);
            }
			
			parameterName = Memory_alloc_zero(char, String_length(parser->currentToken->value) + 1);

            if (parameterName == nullptr) {
                LOG_ERROR("Failed to allocate function parameter name");
                Memory_free(parameterType);
                astFree(ast);
                exit(1);
            }

            String_copy(parameterName, parser->currentToken->value);
            parserEat(parser, TOKEN_ID);

            ast_T* parameter = astInit(AST_VARIABLE_DEFINITION);
            parameter->variableDefinitionType = parameterType;
            parameter->variableDefinitionVariableName = parameterName;
            parameter->variableDefinitionValue = nullptr;
            parameter->variableDefinitionIsReference = isReference;
            parameter->variableDefinitionIsConstant = isConstant;
            parameter->scope = scope;

            size_t newSize = ast->functionDefinitionArgsSize + 1;
			
			ast_T** newArgs = Memory_realloc(ast->functionDefinitionArgs, newSize);

            if (newArgs == nullptr) {
                LOG_ERROR("Failed to allocate function parameters");
                astFree(parameter);
                astFree(ast);
                exit(1);
            }

            ast->functionDefinitionArgs = newArgs;
            ast->functionDefinitionArgs[newSize - 1] = parameter;
            ast->functionDefinitionArgsSize = newSize;

            if (parser->currentToken->type != TOKEN_COMMA) {
                break;
            }

            parserEat(parser, TOKEN_COMMA);
        }
    }
	
	parserEat(parser, TOKEN_RIGHTPAREN);

	// Parse the return type: -> int, -> float, -> string, -> noval
	parserEat(parser, TOKEN_ARROW);

	if (parser->currentToken->type != TOKEN_ID) {
		parserReportError(parser, "E1116", "Expected a function return type after '->'.");
		astFree(ast);
		exit(1);
	}

	char* returnType = (void*)0;
	const char* typeName = parser->currentToken->value;
	
	
	bool isBuiltinType = String_compare(typeName, "int") || String_compare(typeName, "float") || String_compare(typeName, "string") || 
						 String_compare(typeName, "bool") || String_compare(typeName, "noval") || String_compare(typeName, "construct") || 
						 String_compare(typeName, "auto");
						 
	if (isBuiltinType) {
		returnType = Memory_alloc_zero(char, String_length(typeName) + 1);
		
		if (returnType == nullptr) {
			LOG_ERROR("Failed to allocate function return type");
			astFree(ast);
			exit(1);
		}
		
		String_copy(returnType, typeName);
		parserEat(parser, TOKEN_ID);
	}
	else {
		// parse construct types, including qualified construct names.
		returnType = parserParseQualifiedConstructName(parser, scope);
	}
	
	if (returnType == nullptr) {
		astFree(ast);
		exit(1);
	}
	
	bool isConstructReturnType = scopeGetQualifiedConstructDefinition(scope, returnType) != (void*)0;
	
	if (isBuiltinType == false && isConstructReturnType == false) {
		char message[256];

		snprintf(message, sizeof(message), "Unknown function return type '%s'.", returnType);

		parserReportError(parser, "E1117", message);
		Memory_free(returnType);
		astFree(ast);
		exit(1);
	}
	
	ast->functionDefinitionReturnType = returnType;
	
	parserEat(parser, TOKEN_LEFTBRACE);
	ast->functionDefinitionBody = parserParseBodyStatement(parser, scope); // the function body is a compound
	parserEat(parser, TOKEN_RIGHTBRACE);
	
	ast->scope = scope;
	
	return ast;
}

/*
 * Parses a return statement and its optional return expression.
 *
 * Parameters:
 *   parser - Parser containing the current token stream.
 *   scope  - Scope used to parse the return expression.
 *
 * Returns:
 *   The AST node representing the return statement.
 */

ast_T* parserParseReturnStatement(parser_T* parser, scope_T* scope) {
	ast_T* returnStatement = astInit(AST_RETURN);
	parserSetNodeLocation(returnStatement, parser->currentToken);
	
	parserEat(parser, TOKEN_ID);	// return
	
	returnStatement->scope = scope;
	
	if (parser->currentToken->type != TOKEN_SEMI && parser->currentToken->type != TOKEN_RIGHTBRACE) {
		returnStatement->returnValue = parserParseBooleanExpression(parser, scope);
	}
	
	return returnStatement;
}
