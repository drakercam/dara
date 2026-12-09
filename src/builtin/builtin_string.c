#include "../include/builtin_registry.h"
#include "../include/builtin_functions.h"

#include <string.h>
#include <stdlib.h>

// Returns the number of characters: std:string.length(s)
value_T* builtinFunctionStringLength(visitor_T* visitor, ast_T** args, int argsSize) {
	if (argsSize != 1) {
		visitorReportDiagnostic(
			visitor,
			argsSize > 0 ? args[0] : NULL,
			"E2033",
			"std:string.length expects exactly one argument."
		);

		return NULL;
	}
	
	value_T* string = visitorVisit(visitor, args[0]);
	if (!string) {
		return NULL;
	}
	
	if (string->type != VALUE_STRING) {
		visitorReportDiagnostic(visitor, args[0], "E3001", "Expected a string argument.");
        valueFree(string);
        return (void*)0;
	}
	
	char* c_string = string->stringValue;
	int64_t length = strlen(c_string);
	
	valueFree(string);
	
	return valueInitInt(length);
}

// Joins two strings: 	std:string.concat(a, b)
value_T* builtinFunctionStringConcat(visitor_T* visitor, ast_T** args, int argsSize) {
	if (argsSize != 2) {
		visitorReportDiagnostic(
			visitor,
			argsSize > 0 ? args[0] : NULL,
			"E2033",
			"std:string.concat expects exactly two arguments."
		);

		return NULL;
	}
	
	value_T* dest = visitorVisit(visitor, args[0]);
	value_T* src = visitorVisit(visitor, args[1]);	
	if (!dest || !src) {
		return NULL;
	}
	
	if (dest->type != VALUE_STRING || src->type != VALUE_STRING) {
		visitorReportDiagnostic(visitor, args[0], "E3001", "Expected string arguments.");
        valueFree(dest);
        valueFree(src);
        return NULL;
	}
	
	char* dest_str = dest->stringValue;
	char* src_str = src->stringValue;
	
	size_t dest_len = strlen(dest_str);
	size_t src_len = strlen(src_str);
	
	char* result = calloc(dest_len + src_len + 1, sizeof(char));
	if (!result) {
		valueFree(dest);
		valueFree(src);
		return NULL;
	}
	
	memcpy(result, dest_str, dest_len);
	memcpy(result + dest_len, src_str, src_len);
	
	value_T* value = valueInitString(result);
	free(result);
	valueFree(dest);
	valueFree(src);
		
	return value;
}

// Compares two strings: std:string.equals(a, b)
value_T* builtinFunctionStringEquals(visitor_T* visitor, ast_T** args, int argsSize) {
	
}

// Extracts part of a string: std:string.substring(s, 2, 5)
value_T* builtinFunctionStringSubstring(visitor_T* visitor, ast_T** args, int argsSize) {
	
}

// Gets a character at an index: std:string.char_at(s, 0)
value_T* builtinFunctionStringCharAt(visitor_T* visitor, ast_T** args, int argsSize) {
	
}

// Checks whether a string contains another: std:string.contains(s, "hello")
value_T* builtinFunctionStringContains(visitor_T* visitor, ast_T** args, int argsSize) {
	
}

// Checks the beginning of a string: std:string.starts_with(s, "pre")
value_T* builtinFunctionStringStartsWith(visitor_T* visitor, ast_T** args, int argsSize) {
	
}

// Checks the ending of a string: std:string.ends_with(s, ".dara")
value_T* builtinFunctionStringEndsWith(visitor_T* visitor, ast_T** args, int argsSize) {
	
}

// 	Finds the first occurrence: std:string.index_of(s, "abc")
value_T* builtinFunctionStringFirstOccurence(visitor_T* visitor, ast_T** args, int argsSize) {
	
}

// Replaces occurrences of a substring: std:string.replace(s, "old", "new")
value_T* builtinFunctionStringReplaceOccurences(visitor_T* visitor, ast_T** args, int argsSize) {
	
}

// Removes leading/trailing whitespace: std:string.trim(s)
value_T* builtinFunctionStringTrim(visitor_T* visitor, ast_T** args, int argsSize) {
	
}

void builtinRegisterString(scope_T* scope) {
	scopeRegisterNativeFunction(scope, "std:string.length", builtinFunctionStringLength);
	scopeRegisterNativeFunction(scope, "std:string.concat", builtinFunctionStringConcat);
	scopeRegisterNativeFunction(scope, "std:string.equals", builtinFunctionStringEquals);
	scopeRegisterNativeFunction(scope, "std:string.substring", builtinFunctionStringSubstring);
	scopeRegisterNativeFunction(scope, "std:string.char_at", builtinFunctionStringCharAt);
	scopeRegisterNativeFunction(scope, "std:string.contains", builtinFunctionStringContains);
	scopeRegisterNativeFunction(scope, "std:string.starts_with", builtinFunctionStringStartsWith);
	scopeRegisterNativeFunction(scope, "std:string.ends_with", builtinFunctionStringEndsWith);
	scopeRegisterNativeFunction(scope, "std:string.index_of", builtinFunctionStringFirstOccurence);
	scopeRegisterNativeFunction(scope, "std:string.replace", builtinFunctionStringReplaceOccurences);
	scopeRegisterNativeFunction(scope, "std:string.trim", builtinFunctionStringTrim);
}
