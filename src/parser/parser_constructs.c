#include "../include/parser.h"

#include <stdlib.h>
#include <stdio.h>
#include <stddef.h>

#include "../ctools/string_handling.h"
#include "../ctools/memory_handling.h"
#include "../ctools/error_handling.h"

/*
 * Checks whether a name identifies a construct type
 * registered in the given scope.
 *
 * Parameters:
 *   scope - Scope in which to search for the construct.
 *   name  - Name of the construct type to check.
 *
 * Returns:
 *   true if the construct exists; otherwise false.
 */
 
 static bool parserIsConstructType(scope_T* scope, const char* name) {
    //~ printf("Checking type: %s (known constructs: %zu)\n",
        //~ name, scope->constructDefinitionsSize);

    return scopeGetConstructDefinition(scope, name) != (void*)0;
}

/*
 * Parses a construct name that may contain nested namespace
 * qualification, such as io:types:Player.
 *
 * Parameters:
 *   parser - Parser containing the current token stream.
 *   scope  - Scope used to validate the qualified construct.
 *
 * Returns:
 *   A dynamically allocated string containing the construct name.
 *   The caller is responsible for freeing the returned string.
 *
 * Terminates the program if the name is malformed, allocation
 * fails, or the qualified construct cannot be resolved.
 */
 
 char* parserParseQualifiedConstructName(parser_T* parser, scope_T* scope) {
    if (parser->currentToken->type != TOKEN_ID) {
        parserReportError(parser, "E1108", "Expected a construct name.");
		exit(1);
    }

    size_t nameLength = strlen(parser->currentToken->value);
	
	char* name = Memory_alloc_zero(char, nameLength + 1);

    if (name == nullptr) {
        LOG_ERROR("Failed to allocate construct name");
        exit(1);
    }

    String_copy(name, parser->currentToken->value);
    parserEat(parser, TOKEN_ID);

    // Unqualified construct names, such as Human.
    if (parser->currentToken->type != TOKEN_COLON) {
        return name;
    }

    // Read each remaining segment of the qualified name.
    while (parser->currentToken->type == TOKEN_COLON) {
        parserEat(parser, TOKEN_COLON);

        if (parser->currentToken->type != TOKEN_ID) {
			parserReportError(parser, "E1107", "Expected an identifier after ':'.");
			Memory_free(name);
			exit(1);
        }

        const char* segment = parser->currentToken->value;
        size_t segmentLength = String_length(segment);
		
		char* expandedName = Memory_realloc(name, nameLength + segmentLength + 2);

        if (expandedName == nullptr) {
            LOG_ERROR("Failed to allocate qualified construct name");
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
 * Parses a construct declaration, including its fields and methods,
 * and registers the resulting definition in the supplied scope.
 *
 * Parameters:
 *   parser - Parser containing the current token stream.
 *   scope  - Scope in which the construct is defined.
 *
 * Returns:
 *   The AST node representing the construct definition.
 */
 
 ast_T* parserParseConstructDefinition(parser_T* parser, scope_T* scope) {
	ast_T* ast = astInit(AST_CONSTRUCT_DEFINITION);
	ast->scope = scope;
	
	parserEat(parser, TOKEN_ID);	// construct keyword
	
	// store the construct name
	if (parser->currentToken->type != TOKEN_ID) {
		parserReportError(parser, "E1108", "Expected a construct name.");
		exit(1);
	}
	
	ast->constructDefinitionName = Memory_alloc_zero(char, String_length(parser->currentToken->value) + 1);
	String_copy(ast->constructDefinitionName, parser->currentToken->value);
	
	parserEat(parser, TOKEN_ID);
	
	// begin construct body
	parserEat(parser, TOKEN_LEFTBRACE);
	
	// Parse fields and methods inside the construct.
	while (parser->currentToken->type != TOKEN_RIGHTBRACE) {
		if (parser->currentToken->type != TOKEN_ID) {
			parserReportError(parser, "E1110", "Expected a field or method declaration.");
			exit(1);
		}

		// Method declaration: func name(...) -> type { ... }
		if (String_compare(parser->currentToken->value, "func")) {
			ast_T* method = parserParseFunctionDefinition(parser, scope);
			
			if (parser->currentToken->type == TOKEN_SEMI) {
				parserEat(parser, TOKEN_SEMI);
			}

			size_t newSize = ast->constructDefinitionMethodsSize + 1;
			
			ast_T** newMethods = Memory_realloc(ast->constructDefinitionMethods, newSize);

			if (newMethods == nullptr) {
				LOG_ERROR("Failed to allocate construct methods");
				astFree(method);
				astFree(ast);
				exit(1);
			}

			ast->constructDefinitionMethods = newMethods;
			ast->constructDefinitionMethods[newSize - 1] = method;
			ast->constructDefinitionMethodsSize = newSize;

			// A method declaration is complete. Parse the next item.
			continue;
		}

		// Otherwise, parse a field declaration as before.


		// Parse the declared type, including optional module qualification.
		char* fieldType = parserParseQualifiedConstructName(parser, scope);

		bool isBuiltinType =
			String_compare(fieldType, "var") ||
			String_compare(fieldType, "auto") ||
			String_compare(fieldType, "int") ||
			String_compare(fieldType, "float") ||
			String_compare(fieldType, "bool") ||
			String_compare(fieldType, "color") ||
			String_compare(fieldType, "string") ||
			String_compare(fieldType, "array");

		bool isConstruct = parserIsConstructType(scope, fieldType);
		bool isNativeType = moduleRegistryGetNativeType(parser->modules, fieldType) != nullptr;

		if (!isBuiltinType && !isConstruct && !isNativeType) {
			char message[256];
			snprintf(message, sizeof(message), "Unknown field type '%s'.", fieldType);
			parserReportError(parser, "E1111", message);
			Memory_free(fieldType);
			exit(1);
		}

		// Preserve var as an alias for auto.
		if (String_compare(fieldType, "var")) {
			Memory_free(fieldType);
			fieldType = Memory_alloc_zero(char, 5);
			IF_NULLPTR_EXIT(fieldType, "Failed to allocate field type", 1);
			String_copy(fieldType, "auto");
		}


		if (parser->currentToken->type != TOKEN_ID) {
			parserReportError(parser, "E1112", "Expected a field name.");
			Memory_free(fieldType);
			exit(1);
		}
		
		char* fieldName = Memory_alloc_zero(char, String_length(parser->currentToken->value));
		if (fieldName == nullptr) {
			LOG_ERROR("Failed to allocate field name");
			Memory_free(fieldType);
			exit(1);
		}
		String_copy(fieldName, parser->currentToken->value);

		parserEat(parser, TOKEN_ID);
		parserEat(parser, TOKEN_SEMI);

		size_t newSize = ast->constructDefinitionFieldsSize + 1;
		
		char** newFields = Memory_realloc(ast->constructDefinitionFields, newSize);

		if (newFields == nullptr) {
			LOG_ERROR("Failed to allocate construct fields");
			Memory_free(fieldName);
			Memory_free(fieldType);
			exit(1);
		}
		ast->constructDefinitionFields = newFields;
		
		char** newTypes = Memory_realloc(ast->constructDefinitionFieldTypes, newSize);

		if (newTypes == nullptr) {
			LOG_ERROR("Failed to allocate construct field types");
			Memory_free(fieldName);
			Memory_free(fieldType);
			exit(1);
		}
		ast->constructDefinitionFieldTypes = newTypes;

		ast->constructDefinitionFields[ast->constructDefinitionFieldsSize] = fieldName;
		ast->constructDefinitionFieldTypes[ast->constructDefinitionFieldsSize] = fieldType;
		ast->constructDefinitionFieldsSize = newSize;
	}
	
	parserEat(parser, TOKEN_RIGHTBRACE);
	
	if (scopeAddConstructDefinition(scope, ast) == nullptr) {
		ERROR_FORMAT("Failed to register construct '%s'\n", ast->constructDefinitionName);
		astFree(ast);
		exit(1);
	}
	
	//~ printf("Registered construct: %s (total: %zu)\n", ast->constructDefinitionName, scope->constructDefinitionsSize);
	
	return ast;
}

/*
 * Parses a construct instantiation and its designated field
 * initializers, such as construct Player(.x = 10).
 *
 * Parameters:
 *   parser - Parser containing the current token stream.
 *   scope  - Scope used to parse the initializer expressions.
 *
 * Returns:
 *   The AST node representing the construct instantiation.
 */

ast_T* parserParseConstructInstantiation(parser_T* parser, scope_T* scope) {
	ast_T* ast = astInit(AST_TYPE_CONSTRUCTOR);
	ast->scope = scope;

	parserEat(parser, TOKEN_ID); // consume "construct"

	ast->typeConstructorName = parserParseQualifiedConstructName(parser, scope);

	parserEat(parser, TOKEN_LEFTPAREN);

	if (parser->currentToken->type != TOKEN_RIGHTPAREN) {
		while (true) {
			// Each initializer starts with a dot.
			parserEat(parser, TOKEN_DOT);

			if (parser->currentToken->type != TOKEN_ID) {
				parserReportError(parser, "E1113", "Expected a field name after '.'.");
				astFree(ast);
				exit(1);
			}

			char* fieldName = Memory_alloc_zero(char, String_length(parser->currentToken->value) + 1);

			if (fieldName == nullptr) {
				LOG_ERROR("Failed to allocate initializer field name");
				astFree(ast);
				exit(1);
			}

			String_copy(fieldName, parser->currentToken->value);
			parserEat(parser, TOKEN_ID);
			parserEat(parser, TOKEN_EQUALS);

			ast_T* fieldValue = parserParseBooleanExpression(parser, scope);

			if (fieldValue == nullptr) {
				Memory_free(fieldName);
				astFree(ast);
				return nullptr;
			}

			size_t newSize = ast->typeConstructorFieldsSize + 1;

			char** newNames = Memory_realloc(ast->typeConstructorFieldNames, newSize);

			if (newNames == nullptr) {
				LOG_ERROR("Failed to allocate initializer names");
				Memory_free(fieldName);
				astFree(fieldValue);
				astFree(ast);
				exit(1);
			}

			ast->typeConstructorFieldNames = newNames;

			ast_T** newValues = Memory_realloc(ast->typeConstructorFieldValues, newSize);

			if (newValues == nullptr) {
				LOG_ERROR("Failed to allocate initializer values");
				Memory_free(fieldName);
				astFree(fieldValue);
				astFree(ast);
				exit(1);
			}

			ast->typeConstructorFieldValues = newValues;

			ast->typeConstructorFieldNames[newSize - 1] = fieldName;
			ast->typeConstructorFieldValues[newSize - 1] = fieldValue;
			ast->typeConstructorFieldsSize = newSize;

			if (parser->currentToken->type != TOKEN_COMMA) {
				break;
			}

			parserEat(parser, TOKEN_COMMA);
		}
	}

	parserEat(parser, TOKEN_RIGHTPAREN);

	return ast;
}
