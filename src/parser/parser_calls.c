#include "../include/parser.h"

#include <stdlib.h>
#include <stdio.h>
#include <stddef.h>

#include "../ctools/string_handling.h"
#include "../ctools/memory_handling.h"
#include "../ctools/error_handling.h"

/*
 * Parses a function name that may contain namespace qualification,
 * such as io:debug:print.
 *
 * Parameters:
 *   parser - Parser containing the current token stream.
 *
 * Returns:
 *   A dynamically allocated string containing the qualified name.
 *   The caller is responsible for freeing the returned string.
 *
 * Terminates the program if the name is malformed or allocation
 * fails.
 */
 
 char* parserParseQualifiedFunctionName(parser_T* parser) {
    if (parser->currentToken->type != TOKEN_ID) {
        parserReportError(parser, "E1106", "Expected a function name.");
		exit(1);
    }

    size_t nameLength = String_length(parser->currentToken->value);
    char* name = Memory_alloc_zero(char, nameLength + 1);

    if (name == nullptr) {
        LOG_ERROR("Failed to allocate function name");
        exit(1);
    }

    String_copy(name, parser->currentToken->value);
    parserEat(parser, TOKEN_ID);

    while (parser->currentToken->type == TOKEN_COLON) {
        parserEat(parser, TOKEN_COLON);

        if (parser->currentToken->type != TOKEN_ID) {
            parserReportError(parser, "E1107", "Expected an identifier after ':'.");
			Memory_free(name);
			exit(1);
        }

        const char* segment = parser->currentToken->value;
        size_t segmentLength = strlen(segment);
		
		char* expandedName = Memory_realloc(name, nameLength + segmentLength + 2);

        if (expandedName == nullptr) {
            LOG_ERROR("Failed to allocate qualified function name");
            Memory_free(name);
            exit(1);
        }

        name = expandedName;
        name[nameLength] = ':';
		
		Memory_copy(name + nameLength + 1, segment, segmentLength + 1);

        nameLength += segmentLength + 1;

        parserEat(parser, TOKEN_ID);
    }

    return name;
}

/*
 * Parses a function call using a name that has already been parsed,
 * including its arguments.
 *
 * Parameters:
 *   parser       - Parser containing the current token stream.
 *   scope        - Scope used to parse the call's arguments.
 *   functionName - Name of the function being called.
 *
 * Returns:
 *   The AST node representing the function call.
 */

ast_T* parserParseFunctionCallNamed(parser_T* parser, scope_T* scope, const char* functionName) {
    ast_T* functionCall = astInit(AST_FUNCTION_CALL);
	
	functionCall->functionCallName = Memory_alloc_zero(char, String_length(functionName) + 1);

    if (functionCall->functionCallName == nullptr) {
        LOG_ERROR("Failed to allocate function call name");
        astFree(functionCall);
        exit(1);
    }

	String_copy(functionCall->functionCallName, functionName);

	parserEat(parser, TOKEN_LEFTPAREN);

	if (parser->currentToken->type != TOKEN_RIGHTPAREN) {
		while (true) {
			ast_T* argument = parserParseBooleanExpression(parser, scope);

			size_t newSize = functionCall->functionCallArgumentsSize + 1;
			
			ast_T** newArguments = Memory_realloc(functionCall->functionCallArguments, newSize);

			if (newArguments == nullptr) {
				LOG_ERROR("Failed to allocate function arguments");
				astFree(argument);
				astFree(functionCall);
				exit(1);
			}

			functionCall->functionCallArguments = newArguments;
			functionCall->functionCallArguments[newSize - 1] = argument;
			functionCall->functionCallArgumentsSize = newSize;

			if (parser->currentToken->type != TOKEN_COMMA) {
				break;
			}

			parserEat(parser, TOKEN_COMMA);
		}
	}

	parserEat(parser, TOKEN_RIGHTPAREN);
	functionCall->scope = scope;

	return functionCall;
}

/*
 * Parses an unqualified function call using the previously consumed
 * function-name token.
 *
 * Parameters:
 *   parser - Parser containing the current token stream.
 *   scope  - Scope used to parse the call's arguments.
 *
 * Returns:
 *   The AST node representing the function call.
 */

ast_T* parserParseFunctionCall(parser_T* parser, scope_T* scope) {
	return parserParseFunctionCallNamed(parser, scope, parser->previousToken->value);
}

ast_T* parserParseTypeConstructor(parser_T* parser, scope_T* scope, const char* typeName, sourceLocation_T startLocation) {
	ast_T* constructor = astInit(AST_TYPE_CONSTRUCTOR);
	constructor->scope = scope;
	constructor->location = startLocation;

	constructor->typeConstructorName = Memory_alloc_zero(char, String_length(typeName) + 1);

	if (constructor->typeConstructorName == nullptr) {
		LOG_ERROR("Failed to allocate type constructor name.");
		astFree(constructor);
		exit(1);
	}

	String_copy(constructor->typeConstructorName, typeName);

	// Parse optional generic type arguments.
	if (parser->currentToken->type == TOKEN_LEFTBRACKET) {
		parserEat(parser, TOKEN_LEFTBRACKET);

		while (true) {
			if (parser->currentToken->type != TOKEN_ID) {
				parserReportError(parser, "E1123", "Expected a type name.");
				astFree(constructor);
				exit(1);
			}

			const char* typeArgument = parser->currentToken->value;

			char** newArguments = Memory_realloc(constructor->typeConstructorTypeArguments, constructor->typeConstructorTypeArgumentsSize + 1);

			if (newArguments == nullptr) {
				LOG_ERROR("Failed to allocate generic type arguments.");
				astFree(constructor);
				exit(1);
			}

			constructor->typeConstructorTypeArguments = newArguments;

			char* argumentCopy = Memory_alloc_zero(char, String_length(typeArgument) + 1);

			if (argumentCopy == nullptr) {
				LOG_ERROR("Failed to allocate generic type argument.");
				astFree(constructor);
				exit(1);
			}

			String_copy(argumentCopy, typeArgument);

			constructor->typeConstructorTypeArguments[constructor->typeConstructorTypeArgumentsSize] = argumentCopy;

			constructor->typeConstructorTypeArgumentsSize++;

			parserEat(parser, TOKEN_ID);

			if (parser->currentToken->type != TOKEN_COMMA) {
				break;
			}

			parserEat(parser, TOKEN_COMMA);
		}

		parserEat(parser, TOKEN_RIGHTBRACKET);
	}

	// Parse constructor arguments.
	if (parser->currentToken->type != TOKEN_LEFTPAREN) {
		parserReportError(parser, "E1124", "Expected '(' after type name.");
		astFree(constructor);
		exit(1);
	}

	parserEat(parser, TOKEN_LEFTPAREN);

	if (parser->currentToken->type != TOKEN_RIGHTPAREN) {
		while (true) {
			ast_T* argument = parserParseBooleanExpression(parser, scope);

			size_t newSize = constructor->typeConstructorArgumentsSize + 1;

			ast_T** newArguments = Memory_realloc(constructor->typeConstructorArguments, newSize);

			if (newArguments == nullptr) {
				LOG_ERROR("Failed to allocate type constructor arguments.");
				astFree(argument);
				astFree(constructor);
				exit(1);
			}

			constructor->typeConstructorArguments = newArguments;
			constructor->typeConstructorArguments[newSize - 1] = argument;
			constructor->typeConstructorArgumentsSize = newSize;

			if (parser->currentToken->type != TOKEN_COMMA) {
				break;
			}

			parserEat(parser, TOKEN_COMMA);
		}
	}

	parserEat(parser, TOKEN_RIGHTPAREN);

	return constructor;
}
