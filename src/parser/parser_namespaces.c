#include "../include/parser.h"

#include <stdlib.h>
#include <stdio.h>
#include <stddef.h>

#include "../ctools/string_handling.h"
#include "../ctools/memory_handling.h"
#include "../ctools/error_handling.h"

/*
 * Parses a namespace declaration, including its body, and registers
 * the resulting namespace definition in the supplied scope.
 *
 * Parameters:
 *   parser - Parser containing the current token stream.
 *   scope  - Scope in which the namespace is declared.
 *
 * Returns:
 *   The AST node representing the namespace definition.
 *
 * Terminates the program if the namespace name is invalid,
 * allocation fails, or registration fails.
 */

ast_T* parserParseNamespaceDefinition(parser_T* parser, scope_T* scope) {
    ast_T* ast = astInit(AST_NAMESPACE_DEFINITION);
    parserSetNodeLocation(ast, parser->currentToken);
    ast->scope = scope;

    parserEat(parser, TOKEN_ID); // namespace keyword

    if (parser->currentToken->type != TOKEN_ID) {
		parserReportError(parser, "E1118", "Expected namespace name.");
        astFree(ast);
        exit(1);
    }
	
	ast->namespaceDefinitionName = Memory_alloc_zero(char, String_length(parser->currentToken->value) + 1);

    if (ast->namespaceDefinitionName == nullptr) {
        LOG_ERROR("Failed to allocate namespace name");
        astFree(ast);
        exit(EXIT_FAILURE);
    }

    String_copy(ast->namespaceDefinitionName, parser->currentToken->value);

    parserEat(parser, TOKEN_ID); // namespace name
    parserEat(parser, TOKEN_LEFTBRACE);
    
    ast_T* existing = scopeGetNamespaceDefinition(scope, ast->namespaceDefinitionName);
    
    if (existing == nullptr) {
		ast->namespaceDefinitionScope = scopeInitChild(scope);
		
		if (!ast->namespaceDefinitionScope) {
			LOG_ERROR("Failed to allocate namespace scope");
			astFree(ast);
			exit(1);
		}
		
		 /*
		 * Register the namespace BEFORE parsing its body.
		 * This allows qualified references such as game:Player
		 * to resolve while we're inside the namespace itself.
		 */

		if (scopeAddNamespaceDefinition(scope, ast) == nullptr) {
			ERROR_FORMAT("Failed to register namespace '%s'", ast->namespaceDefinitionName);
			astFree(ast);
			exit(1);
		}
		
		ast->namespaceDefinitionBody = parserParseBodyStatement(parser, ast->namespaceDefinitionScope);

		parserEat(parser, TOKEN_RIGHTBRACE);

		return ast;
	}
	
	// namespace already exists so parse the new block into its existing scope
	ast->namespaceDefinitionScope = nullptr;
	
	ast_T* newBody = parserParseBodyStatement(parser, existing->namespaceDefinitionScope);
	parserEat(parser, TOKEN_RIGHTBRACE);
	
	ast_T* oldBody = existing->namespaceDefinitionBody;
	
	size_t oldSize = oldBody->compoundSize;
	size_t newSize = newBody->compoundSize;
	size_t totalSize = oldSize + newSize;
	
	if (newSize > 0) {
		ast_T** statements = Memory_realloc(oldBody->compoundValue, totalSize);
		
		if (statements == nullptr) {
			astFree(newBody);
			astFree(ast);
			LOG_ERROR("Failed to append namespace statements.");
			exit(1);
		}
		
		oldBody->compoundValue = statements;
		
		for (size_t i = 0; i < newSize; ++i) {
			oldBody->compoundValue[oldSize + i] = newBody->compoundValue[i];
		}
		
		oldBody->compoundSize = totalSize;
	}
	
	// the statements now belong to old body, free only the temporary compound array and shell.
	Memory_free(newBody->compoundValue);
	Memory_free(newBody);
	ast->namespaceDefinitionBody = nullptr;
	
	astFree(ast);
	
	return astInit(AST_NOOP);
}
