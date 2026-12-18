#include "include/diagnostic.h"

#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>

#include "ctools/error_handling.h"
#include "ctools/string_handling.h"
#include "ctools/memory_handling.h"

static char* diagnosticCopyString(const char* string) {
	if (string == nullptr) {
		return nullptr;
	}

	size_t length = String_length(string) + 1;
	char* copy = Memory_alloc_zero(char, length);

	if (copy != nullptr) {
		Memory_copy(copy, string, length);
	}

	return copy;
}

diagnostic_T* diagnosticInit(diagnosticCategory_T category, const char* code, const char* message, sourceLocation_T location) {
	diagnostic_T* diagnostic = Memory_new_zero(diagnostic_T);
	
	IF_NULLPTR_RETURN_RESULT(diagnostic, "Failed to allocate diagnostic.", nullptr);
	
	diagnostic->code = diagnosticCopyString(code);
	diagnostic->message = diagnosticCopyString(message);
	
	if ((code && !diagnostic->code) || (message && !diagnostic->message)) {
        diagnosticFree(diagnostic);
        return nullptr;
    }
	
	diagnostic->category = category;
	diagnostic->location = location;

	return diagnostic;
}

void diagnosticPrint(const diagnostic_T* diagnostic, const char* filename) {
	IF_NULLPTR_RETURN(diagnostic, "Diagnostic is nullptr");
	
	const char* categoryName = "Error";
	
	switch (diagnostic->category) {
		case DIAGNOSTIC_LEXER:
			categoryName = "Lexical Error";
			break;
		case DIAGNOSTIC_PARSER:
			categoryName = "Syntax Error";
			break;
		case DIAGNOSTIC_RUNTIME:
			categoryName = "Runtime Error";
			break;
	}
	
	fprintf(
		stderr,
		"%s:%zu:%zu: %s[%s]: %s\n",
		filename != nullptr ? filename : "<source>",
		diagnostic->location.line,
		diagnostic->location.column,
		categoryName,
		diagnostic->code != nullptr ? diagnostic->code : "E0000",
		diagnostic->message != nullptr ? diagnostic->message : "Unknown error"
	);
}

void diagnosticFree(diagnostic_T* diagnostic) {
	if (diagnostic == nullptr) {
		return;
	}
	
	Memory_free(diagnostic->code);
	Memory_free(diagnostic->message);
	Memory_free(diagnostic);
}
