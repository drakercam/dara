#include "../include/parser.h"

#include <stdlib.h>
#include <stdio.h>
#include <stddef.h>

#include "../ctools/string_handling.h"
#include "../ctools/memory_handling.h"
#include "../ctools/error_handling.h"

/*
 * Parses an assignment, including its target and assigned expression.
 *
 * Parameters:
 *   parser - Parser containing the current token stream.
 *   scope  - Scope used to parse the assignment.
 *
 * Returns:
 *   The AST node representing the assignment.
 *
 * Terminates the program if the assignment target is invalid.
 */
ast_T* parserParseAssignment(parser_T* parser, scope_T* scope) {
    ast_T* ast = astInit(AST_ASSIGNMENT);
    ast->scope = scope;
    
    // Record the assignment's source location.
	parserSetNodeLocation(ast, parser->currentToken);

    // Parse the complete left-hand side.
    ast->assignmentTarget = parserParsePrimaryExpression(parser, scope);

	// Only variables and member accesses can be assignment targets.
	if (ast->assignmentTarget->type != AST_VARIABLE && ast->assignmentTarget->type != AST_MEMBER_ACCESS) {
		parserReportError(parser, "E1103", "Invalid Assignment Target.");
		astFree(ast);
		exit(1);
	}

    // Record the assignment operator.
    ast->assignmentOperator = parser->currentToken->type;

	if (ast->assignmentOperator != TOKEN_EQUALS && ast->assignmentOperator != TOKEN_PLUS_EQUAL && ast->assignmentOperator != TOKEN_MINUS_EQUAL) {
		parserReportError(parser, "E1104", "Expected an Assignment Operator.");
		astFree(ast);
		exit(1);
	}

    parserEat(parser, ast->assignmentOperator);

    // Parse the right-hand expression.
    ast->assignmentValue = parserParseBooleanExpression(parser, scope);

    return ast;
}

/*
 * Parses a variable reference or an unqualified function call.
 *
 * Parameters:
 *   parser - Parser containing the current token stream.
 *   scope  - Scope used to resolve the variable or call.
 *
 * Returns:
 *   The AST node representing the variable or function call.
 */
 
 ast_T* parserParseVariable(parser_T* parser, scope_T* scope) {
	
	char* tokenValue = parser->currentToken->value;
	sourceLocation_T location = parser->currentToken->location;
	
	parserEat(parser, TOKEN_ID); // var name or function call name
	
	if (parser->currentToken->type == TOKEN_LEFTPAREN) {
		return parserParseFunctionCall(parser, scope);
	}
		
	ast_T* astVariable = astInit(AST_VARIABLE);
	astVariable->location = location;
	astVariable->variableName = Memory_alloc_zero(char, String_length(tokenValue) + 1);
	String_copy(astVariable->variableName, tokenValue);
	
	astVariable->scope = scope;
	
	return astVariable;
}

/*
 * Parses a variable declaration, including its type, name,
 * and initializer expression.
 *
 * Parameters:
 *   parser - Parser containing the current token stream.
 *   scope  - Scope in which the variable is declared.
 *
 * Returns:
 *   The AST node representing the variable definition.
 */
 
 

ast_T* parserParseVariableDefinition(parser_T* parser, scope_T* scope) {
	char* variableDefinitionType = (void*)0;
	bool isConstant = false;
	
	// an optional const qualifer will precede the declared type
	if (parser->currentToken->type == TOKEN_ID && strcmp(parser->currentToken->value, "const") == 0) {
		isConstant = true;
		parserEat(parser, TOKEN_ID);
	}

	if (String_compare(parser->currentToken->value, "var") || String_compare(parser->currentToken->value, "auto") || 
		String_compare(parser->currentToken->value, "int") || String_compare(parser->currentToken->value, "float") || 
		String_compare(parser->currentToken->value, "string") || String_compare(parser->currentToken->value, "bool")) {
		
		const char* typeName = parser->currentToken->value;
		
		variableDefinitionType = Memory_alloc_zero(char, String_length(typeName) + 1);

		if (variableDefinitionType == nullptr) {
			LOG_ERROR("Failed to allocate variable type");
			exit(1);
		}
		
		// var and auto are interchangeable
		if (String_compare(typeName, "var")) {
			String_copy(variableDefinitionType, "auto");
		} else {
			strcpy(variableDefinitionType, typeName);
		}

		parserEat(parser, TOKEN_ID);
		
	} else { variableDefinitionType = parserParseQualifiedConstructName(parser, scope); }
	
	char* variableName = parser->currentToken->value;
	char* variableDefinitionVariableName = Memory_alloc_zero(char, String_length(parser->currentToken->value) + 1);
	String_copy(variableDefinitionVariableName, variableName);
	
	sourceLocation_T startLocation = parser->currentToken->location;
	parserEat(parser, TOKEN_ID); // var name
	
	ast_T* variableDefinition = astInit(AST_VARIABLE_DEFINITION);
	variableDefinition->variableDefinitionType = variableDefinitionType;
	variableDefinition->variableDefinitionVariableName = variableDefinitionVariableName;
	variableDefinition->variableDefinitionValue = nullptr;
	variableDefinition->variableDefinitionIsConstant = isConstant;
	variableDefinition->scope = scope;
	variableDefinition->location = startLocation;
	
	if (parser->currentToken->type == TOKEN_EQUALS) {
		parserEat(parser, TOKEN_EQUALS);
		
		variableDefinition->variableDefinitionValue = parserParseBooleanExpression(parser, scope);
	}
	
	return variableDefinition;	
}
