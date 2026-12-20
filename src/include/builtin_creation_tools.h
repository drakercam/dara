#ifndef BUILTIN_CREATION_TOOLS_H
#define BUILTIN_CREATION_TOOLS_H

#include "visitor.h"

bool builtinArgumentsRequireCount(visitor_T* visitor, ast_T** args, int argsSize, int expected, const char* code, const char* message);
value_T* builtinArgumentGetReadOnly(visitor_T* visitor, ast_T* node, bool* owned);
value_T* builtinArgumentGetMutable(visitor_T* visitor, ast_T* node, const char* invalidCode, const char* invalidMessage, const char* constCode, const char* constMessage);
void builtinArgumentRelease(value_T* value, bool owned);
void builtinArgumentsRelease(value_T** values, bool* owned, int valuesSize);
bool builtinArgumentRequireType(visitor_T* visitor, ast_T* node, const value_T* value, int expectedType, const char* code, const char* message);
bool builtinArgumentRequireNativeType(visitor_T* visitor, ast_T* node, const value_T* value, const nativeType_T* expectedType, const char* code, const char* message);

#endif
