#ifndef BUILTIN_FUNCTIONS_H
#define BUILTIN_FUNCTIONS_H

#include "visitor.h"
#include "ast.h"
#include "value.h"

/*
 * Prints the evaluated arguments of a Dara function call.
 */
value_T* builtinFunctionPrint(visitor_T* visitor, ast_T** args, int argsSize);

/*
 * Adds numeric arguments of the same type.
 */
value_T* builtinFunctionAdd(visitor_T* visitor, ast_T** args, int argsSize);

/*
 * 	Checks the type of a variable at runtime and returns a string containing the type name
 */
 
value_T* builtinFunctionTypeof(visitor_T* visitor, ast_T* arg);

/*
 * 		KEY STD:STRING DARA FUNCTIONS
 */

// Returns the number of characters: std:string.length(s)
value_T* builtinFunctionStringLength(visitor_T* visitor, ast_T** args, int argsSize);

// Joins two strings: 	std:string.concat(a, b)
value_T* builtinFunctionStringConcat(visitor_T* visitor, ast_T** args, int argsSize);

// Compares two strings: std:string.equals(a, b)
value_T* builtinFunctionStringEquals(visitor_T* visitor, ast_T** args, int argsSize);

// Extracts part of a string: std:string.substring(s, 2, 5)
value_T* builtinFunctionStringSubstring(visitor_T* visitor, ast_T** args, int argsSize);

// Gets a character at an index: std:string.char_at(s, 0)
value_T* builtinFunctionStringCharAt(visitor_T* visitor, ast_T** args, int argsSize);

// Checks whether a string contains another: std:string.contains(s, "hello")
value_T* builtinFunctionStringContains(visitor_T* visitor, ast_T** args, int argsSize);

// Checks the beginning of a string: std:string.starts_with(s, "pre")
value_T* builtinFunctionStringStartsWith(visitor_T* visitor, ast_T** args, int argsSize);

// Checks the ending of a string: std:string.ends_with(s, ".dara")
value_T* builtinFunctionStringEndsWith(visitor_T* visitor, ast_T** args, int argsSize);

// 	Finds the first occurrence: std:string.index_of(s, "abc")
value_T* builtinFunctionStringFirstOccurence(visitor_T* visitor, ast_T** args, int argsSize);

// Replaces occurrences of a substring: std:string.replace(s, "old", "new")
value_T* builtinFunctionStringReplaceOccurences(visitor_T* visitor, ast_T** args, int argsSize);

// Removes leading/trailing whitespace: std:string.trim(s)
value_T* builtinFunctionStringTrim(visitor_T* visitor, ast_T** args, int argsSize);

/*
 * 		Builtin Array functions
 */ 
 
value_T* builtinFunctionArraySize(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinFunctionArrayCapacity(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinFunctionArrayAdd(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinFunctionArrayAt(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinFunctionArrayCarve(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinFunctionArrayMend(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinFunctionArrayErase(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinFunctionArrayGrow(visitor_T* visitor, ast_T** args, int argsSize);

/*
 * Builtin raylib Functions
 */
value_T* builtinRaylibFuncInitWindow(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinRaylibFuncWindowShouldClose(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinRaylibFuncBeginDrawing(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinRaylibFuncEndDrawing(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinRaylibFuncCloseWindow(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinRaylibFuncClearBackground(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinRaylibFuncDrawRectangle(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinRaylibFuncSetTargetFPS(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinRaylibFuncDrawFPS(visitor_T* visitor, ast_T** args, int argsSize);

value_T* builtinRaylibFuncDrawPixel(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinRaylibFuncDrawLine(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinRaylibFuncDrawCircle(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinRaylibFuncDrawTriangle(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinRaylibFuncDrawEllipse(visitor_T* visitor, ast_T** args, int argsSize);

value_T* builtinRaylibFuncCheckCollisionRecs(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinRaylibFuncCheckCollisionCircles(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinRaylibFuncCheckCollisionCircleRec(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinRaylibFuncCheckCollisionCircleLine(visitor_T* visitor, ast_T** args, int argsSize);

value_T* builtinRaylibFuncCheckCollisionPointRec(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinRaylibFuncCheckCollisionPointCircle(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinRaylibFuncCheckCollisionPointTriangle(visitor_T* visitor, ast_T** args, int argsSize);
value_T* builtinRaylibFuncCheckCollisionRecs(visitor_T* visitor, ast_T** args, int argsSize);
/*
 * Resolves a raylib constant such as rl:WHITE or rl:BLUE.
 * Returns NULL if the name is not a recognized raylib constant.
 */
value_T* builtinRaylibGetConstant(const char* name);

#endif
