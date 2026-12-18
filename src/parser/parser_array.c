#include "../include/parser.h"

#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>

#include "../ctools/string_handling.h"
#include "../ctools/memory_handling.h"
#include "../ctools/error_handling.h"

/*
 * 	Parses an array constructor
 */

ast_T* parserParseArrayConstructor(parser_T* parser, scope_T* scope, sourceLocation_T startLocation) {
	ast_T* arrayConstructor = astInit(AST_ARRAY_CONSTRUCTOR);
	arrayConstructor->scope = scope;
	arrayConstructor->location = startLocation;
	
	// std:array'(...) -> [type]
	parserEat(parser, TOKEN_LEFTPAREN);

	// The capacity is optional. Omitted capacity defaults to 1.
	if (parser->currentToken->type != TOKEN_RIGHTPAREN) {
		arrayConstructor->arrayConstructorCapacity = parserParseBooleanExpression(parser, scope);
	}

	parserEat(parser, TOKEN_RIGHTPAREN);
	parserEat(parser, TOKEN_ARROW);

	if (parser->currentToken->type != TOKEN_ID) {
		parserReportError(parser, "E1102", "Expected an element type after '->' in array constructor.");
		astFree(arrayConstructor);
		exit(1);
	}

	const char* elementType = parser->currentToken->value;

	arrayConstructor->arrayConstructorElementType = Memory_alloc_zero(char, String_length(elementType) + 1);

	if (arrayConstructor->arrayConstructorElementType == nullptr) {
		astFree(arrayConstructor);
		LOG_ERROR("Failed to allocate array element type.");
		exit(1);
	}

	String_copy(arrayConstructor->arrayConstructorElementType, elementType);

	parserEat(parser, TOKEN_ID);

	return arrayConstructor;
}
