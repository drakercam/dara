#include "../include/parser.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/*
 * Parses addition and subtraction expressions.
 *
 * Parameters:
 *   parser - Parser containing the current token stream.
 *   scope  - Scope used to parse the expression.
 *
 * Returns:
 *   The AST node representing the expression.
 */

ast_T* parserParseAdditionSubtraction(parser_T* parser, scope_T* scope) {
	ast_T* left = parserParseMultiplicationDivision(parser, scope);

	while (parser->currentToken->type == TOKEN_PLUS || parser->currentToken->type == TOKEN_MINUS) {
		token_T* operationToken = parser->currentToken;
		int operationType = parser->currentToken->type;
		parserEat(parser, operationType);

		ast_T* right = parserParseMultiplicationDivision(parser, scope);

		ast_T* operation = astInit(AST_BINARY_OPERATION);
		parserSetNodeLocation(operation, operationToken);
		operation->binaryOperationLeft = left;
		operation->binaryOperationRight = right;
		operation->binaryOperationType = operationType;
		operation->scope = scope;

		left = operation;
	}

	return left;
}

/*
 * Parses multiplication and division expressions, which have
 * higher precedence than addition and subtraction.
 *
 * Parameters:
 *   parser - Parser containing the current token stream.
 *   scope  - Scope used to parse the expression.
 *
 * Returns:
 *   The AST node representing the term.
 */

ast_T* parserParseMultiplicationDivision(parser_T* parser, scope_T* scope) {
	ast_T* left = parserParseUnaryExpression(parser, scope);

	while (parser->currentToken->type == TOKEN_MULTIPLY || parser->currentToken->type == TOKEN_DIVIDE || parser->currentToken->type == TOKEN_MODULUS) {
		token_T* operationToken = parser->currentToken;
		int operationType = parser->currentToken->type;
		parserEat(parser, operationType);

		ast_T* right = parserParseUnaryExpression(parser, scope);

		ast_T* operation = astInit(AST_BINARY_OPERATION);
		parserSetNodeLocation(operation, operationToken);
		operation->binaryOperationLeft = left;
		operation->binaryOperationRight = right;
		operation->binaryOperationType = operationType;
		operation->scope = scope;

		left = operation;
	}

	return left;
}

/*
 * Parses comparison expressions, including equality and
 * relational operators.
 *
 * Parameters:
 *   parser - Parser containing the current token stream.
 *   scope  - Scope used to parse the comparison.
 *
 * Returns:
 *   The AST node representing the comparison expression.
 */

ast_T* parserParseBooleanExpression(parser_T* parser, scope_T* scope) {
	ast_T* left = parserParseAdditionSubtraction(parser, scope);

	while (parser->currentToken->type == TOKEN_EQUAL_EQUAL || parser->currentToken->type == TOKEN_LESS ||
		   parser->currentToken->type == TOKEN_MORE || parser->currentToken->type == TOKEN_LESS_THAN_EQUAL ||
		   parser->currentToken->type == TOKEN_MORE_THAN_EQUAL || parser->currentToken->type == TOKEN_NOT_EQUAL)
	{
		sourceLocation_T operationLocation = parser->currentToken->location;
		int operationType = parser->currentToken->type;

		parserEat(parser, operationType);

		ast_T* right = parserParseAdditionSubtraction(parser, scope);

		ast_T* operation = astInit(AST_BINARY_OPERATION);
		operation->location = operationLocation;
		operation->binaryOperationLeft = left;
		operation->binaryOperationRight = right;
		operation->binaryOperationType = operationType;
		operation->scope = scope;

		left = operation;
	}

	return left;
}

/*
 * Parses unary expressions, including logical negation.
 *
 * Parameters:
 *   parser - Parser containing the current token stream.
 *   scope  - Scope used to parse the expression.
 *
 * Returns:
 *   The AST node representing the unary expression or its operand.
 */

ast_T* parserParseUnaryExpression(parser_T* parser, scope_T* scope) {
	if (parser->currentToken->type == TOKEN_NOT || parser->currentToken->type == TOKEN_MINUS) {
		token_T* operationToken = parser->currentToken;
		int operationType = parser->currentToken->type;
		parserEat(parser, operationType);

		ast_T* operand = parserParseUnaryExpression(parser, scope);

		ast_T* operation = astInit(AST_UNARY_OPERATION);
		parserSetNodeLocation(operation, operationToken);
		operation->unaryOperationOperand = operand;
		operation->unaryOperationType = operationType;
		operation->scope = scope;

		return operation;
	}

	return parserParsePrimaryExpression(parser, scope);
}
