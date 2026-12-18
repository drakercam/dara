#include "include/lexer.h"
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <stddef.h>

#include "ctools/memory_handling.h"
#include "ctools/error_handling.h"
#include "ctools/string_handling.h"

#define NEW_LINE 10

static token_T* lexerCreateToken(lexer_T* lexer, int type, char* value, size_t startLine, size_t startColumn, size_t length) {
	token_T* token = tokenInit(type, value);
	
	token->location.line = startLine;
	token->location.column = startColumn;
	token->location.length = length;
	
	return token;
}

static void lexerReportDiagnostic(lexer_T* lexer, const char* code, const char* message, size_t line, size_t column, size_t length) {
	sourceLocation_T location = {0};

	location.line = line;
	location.column = column;
	location.length = length;

	diagnostic_T* diagnostic = diagnosticInit(DIAGNOSTIC_LEXER, (char*)code, (char*)message, location);
	
	IF_NULLPTR_RETURN(diagnostic, "Failed to initialize lexer diagnostic");

	diagnosticPrint(diagnostic, lexer->fileName);
	diagnosticFree(diagnostic);
}

lexer_T* lexerInit(char* contents, const char* fileName) {
	lexer_T* lexer = Memory_new_zero(lexer_T);
	
	IF_NULLPTR_RETURN_RESULT(lexer, "Failed to initialize lexer.", nullptr);
	
	lexer->contents = contents;
	lexer->fileName = fileName;
	lexer->index = 0;
	lexer->c = contents[lexer->index];
	
	lexer->line = 1;
	lexer->column = 1;
	
	return lexer;
}

void lexerFree(lexer_T* lexer) {
	if (lexer == nullptr) {
		return;
	}
		
	Memory_free(lexer->contents);
	Memory_free(lexer);
}

void lexerAdvance(lexer_T* lexer) {    
    IF_ERROR_RETURN(Char_is_char(lexer->c, '\0'), "Current character is a null terminator.");
    IF_ERROR_RETURN(lexer->index >= String_length(lexer->contents), "Current index is greater than the length of the file contents.");

    if (Char_is_char(lexer->c, '\n')) {
        lexer->line++;
        lexer->column = 1;
    }
    else {
        lexer->column++;
    }

    lexer->index++;
    lexer->c = lexer->contents[lexer->index];
}

void lexerSkipWhitespace(lexer_T* lexer) {
	while (Char_is_space(lexer->c)) {	// skip new lines too
		lexerAdvance(lexer);
	}
}

void lexerSkipComment(lexer_T* lexer) {
	while (!Char_is_char(lexer->c, '\n') && !Char_is_char(lexer->c, '\0')) {
		lexerAdvance(lexer);
	}
}

static char* lexerBuildValue(const char c1, const char c2) {
	char* value = Memory_alloc_zero(char, 3);
	IF_NULLPTR_RETURN_RESULT(value, "Failed to allocate lexer value.", nullptr);
	
	value[0] = c1;
	value[1] = c2;
	
	return value;
}

token_T* lexerGetNextToken(lexer_T* lexer) {
	while (!Char_is_char(lexer->c, '\0') && lexer->index < String_length(lexer->contents)) {
		if (Char_is_space(lexer->c)) {
			lexerSkipWhitespace(lexer);
			continue;
		}
		
		if (Char_is_digit(lexer->c))
			return lexerCollectNumber(lexer);

		if (Char_is_alpha(lexer->c) || Char_is_char(lexer->c, '_'))
			return lexerCollectID(lexer);
		
		if (Char_is_char(lexer->c, '"')) {
			return lexerCollectString(lexer);
		}
		
		switch (lexer->c) {
			case '=':
				if (Char_is_char(lexer->contents[lexer->index + 1], '=')) {
					char* value = lexerBuildValue('=', '=');
					
					return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_EQUAL_EQUAL, value));
				}
				return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_EQUALS, lexerGetCurrCharAsStr(lexer)));
				break;
			case ';':
				return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_SEMI, lexerGetCurrCharAsStr(lexer)));
				break;
			case '(':
				return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_LEFTPAREN, lexerGetCurrCharAsStr(lexer)));
				break;
			case ')':
				return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_RIGHTPAREN, lexerGetCurrCharAsStr(lexer)));
				break;
			case '[':
				return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_LEFTBRACKET, lexerGetCurrCharAsStr(lexer)));
				break;
			case ']':
				return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_RIGHTBRACKET, lexerGetCurrCharAsStr(lexer)));
				break;
			case '{':
				return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_LEFTBRACE, lexerGetCurrCharAsStr(lexer)));
				break;
			case '}':
				return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_RIGHTBRACE, lexerGetCurrCharAsStr(lexer)));
				break;
			case '#':
				lexerSkipComment(lexer);
				break;
			case ',':
				return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_COMMA, lexerGetCurrCharAsStr(lexer)));
				break;
			case '%':
				return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_MODULUS, lexerGetCurrCharAsStr(lexer)));
				break;
			case '@':
				return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_AT, lexerGetCurrCharAsStr(lexer)));
				break;		
			case '+':
				if (Char_is_char(lexer->contents[lexer->index + 1], '=')) {	// += operator
					char* value = lexerBuildValue('+', '=');
										
					return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_PLUS_EQUAL, value));
				}
				return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_PLUS, lexerGetCurrCharAsStr(lexer)));
				break;
			case '-':
				if (Char_is_char(lexer->contents[lexer->index + 1], '=')) {	// -= operator
					char* value = lexerBuildValue('-', '=');
										
					return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_MINUS_EQUAL, value));
				}
				if (Char_is_char(lexer->contents[lexer->index + 1], '>')) {	// arrow operator
					char* value = lexerBuildValue('-', '>');

					return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_ARROW, value));
				}
			
				return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_MINUS, lexerGetCurrCharAsStr(lexer)));
				break;
			case '*':
				return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_MULTIPLY, lexerGetCurrCharAsStr(lexer)));
				break;
			case '/':
				return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_DIVIDE, lexerGetCurrCharAsStr(lexer)));
				break;
			case '<':	// handle < and <=
				if (Char_is_char(lexer->contents[lexer->index + 1], '=')) {
					char* value = lexerBuildValue('<', '=');
					
					return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_LESS_THAN_EQUAL, value));
				}
			
				return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_LESS, lexerGetCurrCharAsStr(lexer)));
				break;
			case '>':	// handle > and >=
				if (Char_is_char(lexer->contents[lexer->index + 1], '=')) {
					char* value = lexerBuildValue('>', '=');
					
					return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_MORE_THAN_EQUAL, value));
				}
				return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_MORE, lexerGetCurrCharAsStr(lexer)));
				break;
				
			case '!':	// handle ! and !=
				if (Char_is_char(lexer->contents[lexer->index + 1], '=')) {
					char* value = lexerBuildValue('!', '=');
					
					return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_NOT_EQUAL, value));
				}
				return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_NOT, lexerGetCurrCharAsStr(lexer)));
				break;
				
			case '.': {
				return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_DOT, lexerGetCurrCharAsStr(lexer)));
				break;
			}
			
			case ':': {
				return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_COLON, lexerGetCurrCharAsStr(lexer)));
				break;
			}
			
			case '&': {
				return lexerAdvanceWithToken(lexer, tokenInit(TOKEN_AMPERSAND, lexerGetCurrCharAsStr(lexer)));
				break;
			}
			
			default: {
				char message[128];

				snprintf(message, sizeof(message), "Unknown character '%c' (%d).", lexer->c, (unsigned char)lexer->c);

				lexerReportDiagnostic(lexer, "E1001", message, lexer->line, lexer->column, 1);

				lexerAdvance(lexer);
				break;
			}
		}
	}
	
	return tokenInit(TOKEN_EOF, nullptr);
}

token_T* lexerCollectString(lexer_T* lexer) {
	size_t startLine = lexer->line;
	size_t startColumn = lexer->column;
	size_t startIndex = lexer->index;
	
	lexerAdvance(lexer);	// skip the quotes we are encountering
	
	char* value = Memory_new_zero(char);
	value[0] = '\0';
	
	while (!Char_is_char(lexer->c, '"')) {
		char* s = lexerGetCurrCharAsStr(lexer);
		value = realloc(value, (strlen(value) + strlen(s) + 1) * sizeof(char));
		String_cat(value, s);
		Memory_free(s);
		
		lexerAdvance(lexer);
	}
	
	lexerAdvance(lexer);    // skip closing quote
		
	return lexerCreateToken(lexer, TOKEN_STRING, value, startLine, startColumn, lexer->index - startIndex);
}

token_T* lexerCollectNumber(lexer_T* lexer) {
	size_t startLine = lexer->line;
	size_t startColumn = lexer->column;
	size_t startIndex = lexer->index;
	
	char* value = Memory_new_zero(char);
    value[0] = '\0';
    
    bool isFloat = false;

    while (Char_is_digit(lexer->c) || (Char_is_char(lexer->c, '.') && !isFloat)) {
        if (Char_is_char(lexer->c, '.')) {
			isFloat = true;
		}
        
        char* s = lexerGetCurrCharAsStr(lexer);
		
		value = Memory_realloc(value, strlen(value) + strlen(s) + 1);

        String_cat(value, s);
        Memory_free(s);

        lexerAdvance(lexer);
    }

	return lexerCreateToken(lexer, TOKEN_NUMBER, value, startLine, startColumn, lexer->index - startIndex);
}

token_T* lexerCollectID(lexer_T* lexer) {	
	size_t startLine = lexer->line;
	size_t startColumn = lexer->column;
	size_t startIndex = lexer->index;
	
	char* value = Memory_new_zero(char);
	value[0] = '\0';
	
	while (Char_is_alnum(lexer->c) || Char_is_char(lexer->c, '_')) {	// while the character is alphanumeric
		char* s = lexerGetCurrCharAsStr(lexer);
		value = Memory_realloc(value, strlen(value) + strlen(s) + 1);
		String_cat(value, s);
		Memory_free(s);
		
		lexerAdvance(lexer);
	}
	
	//~ printf(
		//~ "LEXER ID: '%s' | length: %zu | index: %zu\n",
		//~ value,
		//~ strlen(value),
		//~ lexer->index
	//~ );
		
	return lexerCreateToken(lexer, TOKEN_ID, value, startLine, startColumn, lexer->index - startIndex);
}

token_T* lexerAdvanceWithToken(lexer_T* lexer, token_T* token) {
    token->location.line = lexer->line;
    token->location.column = lexer->column;
    token->location.length = String_length(token->value);

    size_t length = token->location.length;

    for (size_t i = 0; i < length; i++) {
        lexerAdvance(lexer);
    }

    return token;
}

char* lexerGetCurrCharAsStr(lexer_T* lexer) {	// for single chars
	char* str = Memory_alloc_zero(char, 2);
	str[0] = lexer->c;
	str[1] = '\0';
	
	return str;
}
