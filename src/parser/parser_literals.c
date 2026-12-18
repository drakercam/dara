#include "../include/parser.h"

#include <stdlib.h>
#include <stddef.h>

#include "../ctools/string_handling.h"
#include "../ctools/memory_handling.h"
#include "../ctools/error_handling.h"
/*
 * Parses a string literal and stores its value in a string AST node.
 *
 * Parameters:
 *   parser - Parser containing the current string token.
 *   scope  - Scope associated with the parsed expression.
 *
 * Returns:
 *   The AST node representing the string literal.
 */

ast_T* parserParseString(parser_T* parser, scope_T* scope) {
	
	ast_T* astString = astInit(AST_STRING);
	parserSetNodeLocation(astString, parser->currentToken);
	astString->stringValue = Memory_alloc_zero(char, String_length(parser->currentToken->value) + 1);
    String_copy(astString->stringValue, parser->currentToken->value);
	
	parserEat(parser, TOKEN_STRING);
	
	astString->scope = scope;
	
	return astString;
}

/*
 * Parses a numeric literal and determines whether it is an integer
 * or floating-point value.
 *
 * Parameters:
 *   parser - Parser containing the current numeric token.
 *   scope  - Scope associated with the parsed expression.
 *
 * Returns:
 *   The AST node representing the numeric literal.
 */

ast_T* parserParseNumber(parser_T* parser, scope_T* scope) {
	ast_T* astNumber = astInit(AST_NUMBER);
	parserSetNodeLocation(astNumber, parser->currentToken);
	astNumber->numberIsFloat = String_first_occurence( '.', parser->currentToken->value) != nullptr;
	astNumber->numberValue = String_to_double(parser->currentToken->value, nullptr);
	
	parserEat(parser, TOKEN_NUMBER);
	
	astNumber->scope = scope;
	
	return astNumber;
}
