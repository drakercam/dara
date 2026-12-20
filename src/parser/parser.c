#include "../include/parser.h"
#include "../include/diagnostic.h"

#include <stdlib.h>
#include <stdio.h>
#include <stddef.h>

#include "../ctools/string_handling.h"
#include "../ctools/memory_handling.h"
#include "../ctools/error_handling.h"

/*
 * Builds the namespace prefix for a scope.
 *
 * Example:
 *   root -> a -> nested
 *   returns "a:nested:"
 */
static char* parserGetNamespacePrefix(scope_T* scope) {
    if (scope == nullptr || scope->parent == nullptr) {
        return calloc(1, 1);
    }

    char* prefix = parserGetNamespacePrefix(scope->parent);

    IF_NULLPTR_RETURN_RESULT(prefix, "Namespace prefix is nullptr.", nullptr);
    
    scope_T* parent = scope->parent;

    for (size_t i = 0; i < parent->namespaceDefinitionsSize; ++i) {
        ast_T* namespaceDefinition = parent->namespaceDefinitions[i];

        if (namespaceDefinition->namespaceDefinitionScope != scope) {
            continue;
        }

        const char* name = namespaceDefinition->namespaceDefinitionName;

        size_t prefixLength = String_length(prefix);
        size_t nameLength = String_length(name);
        size_t newLength = prefixLength + nameLength + 2;
		
		char* newPrefix = Memory_realloc(prefix, newLength);

        if (newPrefix == nullptr) {
            Memory_free(prefix);
            return nullptr;
        }

        prefix = newPrefix;

        Memory_copy(prefix + prefixLength, name, nameLength);
        prefix[prefixLength + nameLength] = ':';
        prefix[prefixLength + nameLength + 1] = '\0';

        break;
    }

    return prefix;
}

/*
 * Returns the root scope.
 */
static scope_T* parserGetRootScope(scope_T* scope) {
    while (scope && scope->parent) {
        scope = scope->parent;
    }

    return scope;
}

/*
 * Reports a parser diagnostic at the current token's location.
 */
void parserReportError(parser_T* parser, const char* code, const char* message) {
    char* ownedCode = calloc(strlen(code) + 1, sizeof(char));
    char* ownedMessage = calloc(strlen(message) + 1, sizeof(char));

    if (ownedCode == nullptr || ownedMessage == nullptr) {
        Memory_free(ownedCode);
        Memory_free(ownedMessage);
        LOG_ERROR("Failed to allocate diagnostic.");
        exit(1);
    }

    String_copy(ownedCode, code);
    String_copy(ownedMessage, message);

    diagnostic_T* diagnostic = diagnosticInit(DIAGNOSTIC_PARSER, ownedCode, ownedMessage, parser->currentToken->location);

    if (diagnostic == nullptr) {
        Memory_free(ownedCode);
        Memory_free(ownedMessage);
        LOG_ERROR("Failed to allocate diagnostic.");
        exit(1);
    }

    diagnosticPrint(diagnostic, parser->fileName);
    diagnosticFree(diagnostic);
}

/*
 * Copies a token's source location to an AST node.
 * The token must remain valid while this function runs.
 */
void parserSetNodeLocation(ast_T* node, const token_T* token) {
    IF_NULLPTR_RETURN(node, "Can't set location, node is nullptr.");
    IF_NULLPTR_RETURN(token, "Can't set location, token is nullptr");

    node->location = token->location;
}

static bool parserLooksLikeTypedDeclaration(parser_T* parser) {
    lexer_T lookahead = *parser->lexer;

    token_T* token = lexerGetNextToken(&lookahead);
    bool result = false;

    // Ordinary declarations: int x = ...
    if (token->type == TOKEN_ID) {
        tokenFree(token);

        token = lexerGetNextToken(&lookahead);
        result = token->type == TOKEN_EQUALS;

        tokenFree(token);
        return result;
    }

    // Qualified declarations: std:array x = ...
    if (token->type != TOKEN_COLON) {
        tokenFree(token);
        return false;
    }

    tokenFree(token);

    // Consume the first namespace/construct segment.
    token = lexerGetNextToken(&lookahead);

    if (token->type != TOKEN_ID) {
        tokenFree(token);
        return false;
    }

    tokenFree(token);
    token = lexerGetNextToken(&lookahead);

    // Consume any additional qualified segments.
    while (token->type == TOKEN_COLON) {
        tokenFree(token);

        token = lexerGetNextToken(&lookahead);

        if (token->type != TOKEN_ID) {
            tokenFree(token);
            return false;
        }

        tokenFree(token);
        token = lexerGetNextToken(&lookahead);
    }

    // The next identifier is the variable name.
    if (token->type == TOKEN_ID) {
        tokenFree(token);

        token = lexerGetNextToken(&lookahead);
        result = token->type == TOKEN_EQUALS;
    }

    tokenFree(token);
    return result;
}


static bool parserLooksLikeAssignment(parser_T* parser) {
    lexer_T lookahead = *parser->lexer;
    token_T* token = lexerGetNextToken(&lookahead);

    // Skip a chain such as .health or .stats.health.
    while (token->type == TOKEN_DOT) {
        tokenFree(token);

        token = lexerGetNextToken(&lookahead);

        if (token->type != TOKEN_ID) {
            tokenFree(token);
            return false;
        }

        tokenFree(token);
        token = lexerGetNextToken(&lookahead);
    }

    bool result = token->type == TOKEN_EQUALS || token->type == TOKEN_PLUS_EQUAL || token->type == TOKEN_MINUS_EQUAL;

    tokenFree(token);

    return result;
}


parser_T* parserInit(lexer_T* lexer, moduleRegistry_T* modules) {
	parser_T* parser = calloc(1, sizeof(parser_T));
	parser->lexer = lexer;
	parser->modules = modules;
	parser->currentToken = lexerGetNextToken(lexer);
	parser->previousToken = (void*)0;

	parser->scope = scopeInit();

	return parser;
}

void parserFree(parser_T* parser) {
	if (parser == nullptr) {
		return;
	}
	
	tokenFree(parser->previousToken);
	tokenFree(parser->currentToken);
	
	scopeFree(parser->scope);
	
	Memory_free(parser);
}


/*
 * Returns a human-readable name for a token type.
 */
static const char* parserTokenTypeName(int tokenType) {
    switch (tokenType) {
        case TOKEN_ID:              return "identifier";
        case TOKEN_EQUALS:          return "'='";
        case TOKEN_STRING:          return "string literal";
        case TOKEN_NUMBER:          return "number";
        case TOKEN_PLUS:            return "'+'";
        case TOKEN_MINUS:           return "'-'";
        case TOKEN_PLUS_EQUAL:      return "'+='";
        case TOKEN_MINUS_EQUAL:     return "'-='";
        case TOKEN_ARROW:           return "'->'";
        case TOKEN_MULTIPLY:        return "'*'";
        case TOKEN_DIVIDE:          return "'/'";
        case TOKEN_EQUAL_EQUAL:     return "'=='";
        case TOKEN_LESS:            return "'<'";
        case TOKEN_MORE:            return "'>'";
        case TOKEN_LESS_THAN_EQUAL: return "'<='";
        case TOKEN_MORE_THAN_EQUAL: return "'>='";
        case TOKEN_NOT_EQUAL:       return "'!='";
        case TOKEN_NOT:             return "'!'";
        case TOKEN_SEMI:            return "';'";
        case TOKEN_LEFTPAREN:       return "'('";
        case TOKEN_RIGHTPAREN:      return "')'";
        case TOKEN_LEFTBRACE:       return "'{'";
        case TOKEN_RIGHTBRACE:      return "'}'";
        case TOKEN_COMMA:           return "','";
        case TOKEN_COLON:           return "':'";
        case TOKEN_DOT:             return "'.'";
        case TOKEN_AMPERSAND:       return "'&'";
        case TOKEN_EOF:             return "end of file";
        default:                    return "unknown token";
    }
}

/*
 * Consumes the current token if it matches the expected type.
 * Otherwise, reports a syntax diagnostic and terminates parsing.
 */
void parserEat(parser_T* parser, unsigned char tokenType) {
	
    if (parser->currentToken->type == tokenType) {
        tokenFree(parser->previousToken);
        parser->previousToken = parser->currentToken;
        parser->currentToken = lexerGetNextToken(parser->lexer);
        return;
    }

	char message[512];

	snprintf(message, sizeof(message), "Expected %s, but found %s%s%s.",
		parserTokenTypeName(tokenType), parser->currentToken->value != nullptr ? "'" : "",
		parser->currentToken->value != nullptr ? parser->currentToken->value : parserTokenTypeName(parser->currentToken->type),
		parser->currentToken->value != nullptr ? "'" : "");

	parserReportError(parser, "E1101", message);
	exit(1);
}

ast_T* parserParse(parser_T* parser, scope_T* scope) {
	return parserParseBodyStatement(parser, scope);
}

ast_T* parserParseStatement(parser_T* parser, scope_T* scope) {
	if (parser->currentToken->type == TOKEN_AT) {
		return parserParseImport(parser);
	}
	
    if (parser->currentToken->type == TOKEN_ID) {
		
        const char* value = parser->currentToken->value;

		if (String_compare(value, "if")) {
			return parserParseIfStatement(parser, scope);
		}
		
		if (String_compare(value, "while")) {
			return parserParseWhileLoop(parser, scope);
		}
		
		if (String_compare(value, "for")) {
			return parserParseForLoop(parser, scope);
		}

        if (String_compare(value, "construct") 	|| String_compare(value, "namespace") 	|| String_compare(value, "var") 	||
			String_compare(value, "auto") 		|| String_compare(value, "int") 		|| String_compare(value, "float") 	||
			String_compare(value, "string") 	|| String_compare(value, "bool") 		|| String_compare(value, "func") 	||
			String_compare(value, "array") 		|| String_compare(value, "return") 		|| String_compare(value, "const")) 	{
				
			return parserParseID(parser, scope);
		}
        
        if (parserLooksLikeTypedDeclaration(parser)) {
			return parserParseVariableDefinition(parser, scope);
		}

		if (parserLooksLikeAssignment(parser)) {
			return parserParseAssignment(parser, scope);
		}

		ast_T* expression = parserParseBooleanExpression(parser, scope);

		if (parser->currentToken->type == TOKEN_EQUALS ||
			parser->currentToken->type == TOKEN_PLUS_EQUAL ||
			parser->currentToken->type == TOKEN_MINUS_EQUAL) {
				
			parserReportError(parser, "E1103", "Invalid assignment target.");

			astFree(expression);
			exit(EXIT_FAILURE);
		}

		return expression;
    }

    return parserParseBooleanExpression(parser, scope);
}

ast_T* parserParseImport(parser_T* parser) {
	parserEat(parser, TOKEN_AT);

	if (parser->currentToken->type != TOKEN_ID ||
		!String_compare(parser->currentToken->value, "import")) {
		parserReportError(parser, "E1125", "Expected 'import' after '@'.");
		exit(1);
	}

	parserEat(parser, TOKEN_ID);
	parserEat(parser, TOKEN_LEFTPAREN);

	if (parser->currentToken->type != TOKEN_STRING) {
		parserReportError(parser, "E1126", "Expected a module name string in import directive.");
		exit(1);
	}

	const char* moduleName = parser->currentToken->value;

	if (!moduleRegistryImport(parser->modules, moduleName)) {
		parserReportError(parser, "E1109", "Failed to import module.");
		exit(1);
	}

	parserEat(parser, TOKEN_STRING);
	parserEat(parser, TOKEN_RIGHTPAREN);

	return astInit(AST_NOOP);
}

static void parserRegisterFunctionDefinition(scope_T* scope, ast_T* statement, ast_T* compound) {
	char* namespacePrefix = parserGetNamespacePrefix(scope);
	
	if (namespacePrefix == nullptr) {
		LOG_ERROR("Failed to allocate namespace prefix.");
		astFree(compound);
		exit(1);
	}
	
	size_t prefixLength = String_length(namespacePrefix);
	size_t nameLength = String_length(statement->functionDefinitionName);
	
	char* qualifiedName = Memory_alloc_zero(char, prefixLength + nameLength + 1);
	
	if (!qualifiedName) {
		LOG_ERROR("Failed to allocated qualified function name.");
		Memory_free(namespacePrefix);
		astFree(compound);
		exit(1);
	}
	
	Memory_copy(qualifiedName, namespacePrefix, prefixLength);
	Memory_copy(qualifiedName + prefixLength, statement->functionDefinitionName, nameLength + 1);
	
	callable_T* callable = scopeRegisterDaraFunction(parserGetRootScope(scope), qualifiedName, statement);
	
	if (callable == nullptr) {
		ERROR_FORMAT("Failed to register function '%s'.", qualifiedName);
		Memory_free(qualifiedName);
		Memory_free(namespacePrefix);
		astFree(compound);
		exit(1);
	}
	
	Memory_free(qualifiedName);
	Memory_free(namespacePrefix);
}

static bool parserIsBlockDefinition(ast_T* statement) {
	
	unsigned char type = statement->type;
	
	return (type == AST_CONSTRUCT_DEFINITION || type == AST_NAMESPACE_DEFINITION ||  type == AST_FUNCTION_DEFINITION || 
			type == AST_FOR_LOOP || type == AST_WHILE_LOOP || type == AST_IF_STATEMENT);
}

ast_T* parserParseBodyStatement(parser_T* parser, scope_T* scope) {
    ast_T* compound = astInit(AST_COMPOUND);
    parserSetNodeLocation(compound, parser->currentToken);
    compound->scope = scope;
    
    while (parser->currentToken->type != TOKEN_RIGHTBRACE && parser->currentToken->type != TOKEN_EOF) {
        ast_T* statement = parserParseStatement(parser, scope);

        if (statement == nullptr) {
            break;
        }

        statement->scope = scope;
		
		// Register function definitions in the callable registry.
		if (statement->type == AST_FUNCTION_DEFINITION) {
			parserRegisterFunctionDefinition(scope, statement, compound);
		}

        size_t newSize = compound->compoundSize + 1;
		
		ast_T** newValue = Memory_realloc(compound->compoundValue, newSize);

        if (newValue == nullptr) {
			LOG_ERROR("Failed to allocate compound statements");
            astFree(statement);
            astFree(compound);
            exit(1);
        }

        compound->compoundValue = newValue;
        compound->compoundValue[newSize - 1] = statement;
        compound->compoundSize = newSize;

		if (parserIsBlockDefinition(statement)) {
			continue;	// no need for semi-colon
		}
		
		unsigned char tokenType = parser->currentToken->type;


        if (tokenType == TOKEN_SEMI) {
            parserEat(parser, TOKEN_SEMI);
        }
		else if (tokenType == TOKEN_EQUALS || tokenType == TOKEN_PLUS_EQUAL || tokenType == TOKEN_MINUS_EQUAL) {
				
			parserReportError(parser, "E1103", "Invalid assignment target.");
			astFree(compound);
			exit(1);
		}
		else if (tokenType != TOKEN_RIGHTBRACE && tokenType != TOKEN_EOF) {
				
			parserReportError(parser,"E1105", "Expected ';' or End of Block.");
			astFree(compound);
			exit(1);
		}
    }

    return compound;
}

static void parserParseMethodCallArguments(parser_T* parser, scope_T* scope, ast_T* methodCall) {
	parserEat(parser, TOKEN_LEFTPAREN);
		
	if (parser->currentToken->type != TOKEN_RIGHTPAREN) {
		while (1) {
			ast_T* argument = parserParseBooleanExpression(parser, scope);
			
			size_t newSize = methodCall->methodCallArgumentsSize+1;
			
			ast_T** newArguments = Memory_realloc(methodCall->methodCallArguments, newSize);
			if (newArguments == nullptr) {
				LOG_ERROR("Failed to allocate method arguments.");
				astFree(argument);
				astFree(methodCall);
				exit(1);
			}
			
			methodCall->methodCallArguments = newArguments;
			methodCall->methodCallArguments[newSize - 1] = argument;
			methodCall->methodCallArgumentsSize = newSize;
			
			if (parser->currentToken->type != TOKEN_COMMA) {
				break;
			}
			
			parserEat(parser, TOKEN_COMMA);
		}
	}
	
	parserEat(parser, TOKEN_RIGHTPAREN);
}

// parse qualified name, handle qualified function calls, qualified variables, qualified construct methods
static ast_T* parserParseQualifiedExpression(parser_T* parser, scope_T* scope, sourceLocation_T location) {
	char* qualifiedName = parserParseQualifiedFunctionName(parser);
	
	bool isBuiltinNamespace = String_compare_n(qualifiedName, "std:", 4);

	// Parse dotted builtin module functions, e.g. std:array.capacity.
	if (isBuiltinNamespace && parser->currentToken->type == TOKEN_DOT) {
		parserEat(parser, TOKEN_DOT);

		if (parser->currentToken->type != TOKEN_ID) {
			parserReportError(parser, "E1120", "Expected a function name after '.'.");
			Memory_free(qualifiedName);
			exit(1);
		}

		const char* segment = parser->currentToken->value;
		size_t segmentLength = String_length(segment);

		char* expandedName = Memory_realloc(
			qualifiedName,
			String_length(qualifiedName) + segmentLength + 2
		);

		if (expandedName == nullptr) {
			LOG_ERROR("Failed to allocate qualified function name");
			Memory_free(qualifiedName);
			exit(1);
		}

		qualifiedName = expandedName;

		size_t nameLength = String_length(qualifiedName);
		qualifiedName[nameLength] = '.';
		Memory_copy(qualifiedName + nameLength + 1, segment, segmentLength + 1);

		parserEat(parser, TOKEN_ID);
	}
	
	// A qualified name followed by '[' is a generic type constructor.
	if (parser->currentToken->type == TOKEN_LEFTBRACKET) {
		ast_T* constructor = parserParseTypeConstructor(parser, scope, qualifiedName, location);
		Memory_free(qualifiedName);
		return constructor;
	}

	// A qualified native type followed by '(' is a type constructor.
	if (parser->currentToken->type == TOKEN_LEFTPAREN) {
		if (moduleRegistryGetNativeType(parser->modules, qualifiedName) != nullptr) {
			ast_T* constructor = parserParseTypeConstructor(parser, scope, qualifiedName, location);
			Memory_free(qualifiedName);
			return constructor;
		}

		ast_T* functionCall = parserParseFunctionCallNamed(parser, scope, qualifiedName);
		Memory_free(qualifiedName);
		return functionCall;
	}
	
	if (scopeGetQualifiedConstructDefinition(scope, qualifiedName) == nullptr && !isBuiltinNamespace) {
		ast_T* variable = astInit(AST_VARIABLE);
		
		variable->variableName = qualifiedName;
		variable->scope = scope;
		variable->location = location;

		return variable;
	}

	char* constructName = qualifiedName;

	parserEat(parser, TOKEN_DOT);

	if (parser->currentToken->type != TOKEN_ID) {
		parserReportError(parser, "E1120", "Expected a method name after a qualified construct.");
		Memory_free(constructName);
		exit(1);
	}

	ast_T* methodCall = astInit(AST_METHOD_CALL);
	methodCall->location = location;
	methodCall->methodCallConstructName = constructName;

	methodCall->methodCallName = Memory_alloc_zero(char, String_length(parser->currentToken->value) + 1);

	if (methodCall->methodCallName == nullptr) {
		LOG_ERROR("Failed to allocate method name\n");
		astFree(methodCall);
		exit(1);
	}

	String_copy(methodCall->methodCallName, parser->currentToken->value);

	parserEat(parser, TOKEN_ID);
	methodCall->scope = scope;

	parserParseMethodCallArguments(parser, scope, methodCall);
	
	return methodCall;
}

// handle .field, .method()
static ast_T* parserParsePostfixExpression(parser_T* parser, scope_T* scope, sourceLocation_T location) {
	ast_T* object;
	
	if (String_compare(parser->currentToken->value, "construct")) {
		object = parserParseConstructInstantiation(parser, scope);
	}
	else if (String_compare(parser->currentToken->value, "true") || String_compare(parser->currentToken->value, "false")) {
		object = astInit(AST_BOOLEAN);
		parserSetNodeLocation(object, parser->currentToken);
		object->booleanValue = String_compare(parser->currentToken->value, "true");
		object->scope = scope;

		parserEat(parser, TOKEN_ID);
	}
	else {
		object = parserParseID(parser, scope);
	}

	while (parser->currentToken->type == TOKEN_DOT) {
		parserEat(parser, TOKEN_DOT);

		if (parser->currentToken->type != TOKEN_ID) {
			parserReportError(parser, "E1121", "Expected field or method name after '.'.");
			astFree(object);
			exit(1);
		}

		char* fieldName = Memory_alloc_zero(char, String_length(parser->currentToken->value) + 1);

		if (fieldName == nullptr) {
			LOG_ERROR("Failed to allocate member name\n");
			astFree(object);
			exit(1);
		}

		String_copy(fieldName, parser->currentToken->value);

		// Consume the field or method name first.
		parserEat(parser, TOKEN_ID);

		// A name followed by '(' is a method call.
		if (parser->currentToken->type == TOKEN_LEFTPAREN) {
			if (object->type != AST_VARIABLE) {
				parserReportError(parser, "E1122", "Expected a construct name before method call.");
				Memory_free(fieldName);
				astFree(object);
				exit(1);
			}

			ast_T* methodCall = astInit(AST_METHOD_CALL);
			methodCall->location = object->location;
			
			methodCall->methodCallConstructName = Memory_alloc_zero(char, String_length(object->variableName) + 1);

			if (methodCall->methodCallConstructName == nullptr) {
				LOG_ERROR("Failed to allocate construct name\n");
				Memory_free(fieldName);
				astFree(object);
				astFree(methodCall);
				exit(EXIT_FAILURE);
			}

			String_copy(methodCall->methodCallConstructName, object->variableName);

			methodCall->methodCallName = fieldName;
			methodCall->scope = scope;

			astFree(object);
			object = nullptr;

			parserParseMethodCallArguments(parser, scope, methodCall);

			object = methodCall;
		}
		else {
			ast_T* member = astInit(AST_MEMBER_ACCESS);

			member->memberAccessObject = object;
			member->memberAccessField = fieldName;
			member->scope = scope;

			object = member;
		}
	}
	
	object->location = location;
	return object;
}

// parse qualified names, boolean literals, construct instantiation, variable identifiers, member access and member method calls
static ast_T* parserParseIdentifierExpression(parser_T* parser, scope_T* scope) {
	// Check whether this is a qualified construct name: std:array...
	sourceLocation_T startLocation = parser->currentToken->location;
	lexer_T lookahead = *parser->lexer;
	token_T* nextToken = lexerGetNextToken(&lookahead);

	bool isQualifiedName = nextToken->type == TOKEN_COLON;
	tokenFree(nextToken);

	if (isQualifiedName) {
		return parserParseQualifiedExpression(parser, scope, startLocation);
	}
		
	return parserParsePostfixExpression(parser, scope, startLocation);
}

// parses basic building blocks of expressions such as literals, identifiers, function calls, construct instantiation, member access
// method calls, parenthesized expressions
ast_T* parserParsePrimaryExpression(parser_T* parser, scope_T* scope) {
    switch (parser->currentToken->type) {
        case TOKEN_STRING:
            return parserParseString(parser, scope);

        case TOKEN_NUMBER:
            return parserParseNumber(parser, scope);

        case TOKEN_ID:
			return parserParseIdentifierExpression(parser, scope);

		case TOKEN_LEFTPAREN: {
			parserEat(parser, TOKEN_LEFTPAREN);

			ast_T* expression = parserParseBooleanExpression(parser, scope);

			parserEat(parser, TOKEN_RIGHTPAREN);
			return expression;
		}

		default: {
			char message[256];

			const char* tokenValue = parser->currentToken->value;
			const char* tokenName = parserTokenTypeName(parser->currentToken->type);

			snprintf(
				message,
				sizeof(message),
				"Expected an expression, but found %s%s%s.",
				tokenValue != nullptr ? "'" : "",
				tokenValue != nullptr ? tokenValue : tokenName,
				tokenValue != nullptr ? "'" : ""
			);

			parserReportError(parser, "E1102", message);
			exit(1);
		}
	}
}

ast_T* parserParseID(parser_T* parser, scope_T* scope) {
	const char* value = parser->currentToken->value;

	if (String_compare(value, "namespace")) {
		return parserParseNamespaceDefinition(parser, scope);
	}
	else if (String_compare(value, "construct")) {
		return parserParseConstructDefinition(parser, scope);
	}
	else if (String_compare(value, "const") || String_compare(value, "var") || String_compare(value, "auto") || String_compare(value, "int") || 
		String_compare(value, "string") || String_compare(value, "bool") || String_compare(value, "float") || String_compare(value, "array")) {	
		return parserParseVariableDefinition(parser, scope);
	}
	else if (String_compare(value, "func")) {
		return parserParseFunctionDefinition(parser, scope);
	}
	else if (String_compare(value, "return")) {
		return parserParseReturnStatement(parser, scope);
	}
	else {
		return parserParseVariable(parser, scope);
	}
}
