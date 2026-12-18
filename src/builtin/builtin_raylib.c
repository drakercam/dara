#include "../include/builtin_registry.h"
#include "../include/builtin_functions.h"

#include <stdio.h>
#include <stdlib.h>
#include <raylib.h>
#include <string.h>
#include <stdint.h>

/*  //////////////////////////////////////////////////
 * 	Key Builtin functions for dara raylib integration
 */ //////////////////////////////////////////////////

/*
 * Builtin raylib InitWindow Function
 */
value_T* builtinRaylibFuncInitWindow(visitor_T* visitor, ast_T** args, int argsSize) {
	if (argsSize != 3) {
		visitorReportDiagnostic(visitor, args[0], "E3003", "rl:InitWindow expects 3 arguments");
		return nullptr;
	}

	// we expect a width, length, and title for the function call
	value_T* width = visitorVisit(visitor, args[0]);
	if (width == nullptr) {
		return nullptr;
	}
	value_T* height = visitorVisit(visitor, args[1]);
	if (height == nullptr) {
		valueFree(width);
		return nullptr;
	}
	value_T* title = visitorVisit(visitor, args[2]);
	if (title == nullptr) {
		valueFree(width);
		valueFree(height);
		return nullptr;
	}

	if (width->type != VALUE_INT || height->type != VALUE_INT || title->type != VALUE_STRING) {
		visitorReportDiagnostic(visitor, args[0], "E3004", "rl:InitWindow expects (int, int, string)");
		valueFree(width);
        valueFree(height);
        valueFree(title);
		
		return nullptr;
	}
	
	InitWindow(width->intValue, height->intValue, title->stringValue);
	valueFree(width);
	valueFree(height);
	valueFree(title);
	return valueInit(VALUE_NULL);
}

value_T* builtinRaylibFuncWindowShouldClose(visitor_T* visitor, ast_T** args, int argsSize) {
	if (argsSize != 0) {
		printf("DEBUG RUNTIME ERROR: rl:WindowShouldClose expects 0 arguments\n");
		return nullptr;
	}
	
	value_T* result = valueInit(VALUE_BOOLEAN);
    result->booleanValue = WindowShouldClose();

    return result;
}

value_T* builtinRaylibFuncBeginDrawing(visitor_T* visitor, ast_T** args, int argsSize) {
	if (argsSize != 0) {
        printf("DEBUG RUNTIME ERROR: rl:BeginDrawing expects 0 arguments\n");
        return nullptr;
    }

    BeginDrawing();

    return valueInit(VALUE_NULL);
}

value_T* builtinRaylibFuncEndDrawing(visitor_T* visitor, ast_T** args, int argsSize) {
	if (argsSize != 0) {
        printf("DEBUG RUNTIME ERROR: rl:EndDrawing expects 0 arguments\n");
        return nullptr;
    }

    EndDrawing();

    return valueInit(VALUE_NULL);
}

value_T* builtinRaylibFuncCloseWindow(visitor_T* visitor, ast_T** args, int argsSize) {
	if (argsSize != 0) {
        printf("DEBUG RUNTIME ERROR: rl:CloseWindow expects 0 arguments\n");
        return nullptr;
    }

    CloseWindow();

    return valueInit(VALUE_NULL);
}

value_T* builtinRaylibFuncSetTargetFPS(visitor_T* visitor, ast_T** args, int argsSize) {
	if (argsSize != 1) {
		printf("DEBUG RUNTIME ERROR: rl:SetTargetFPS expects 1 argument\n");
		return nullptr;
	}
	
	value_T* fps = visitorVisit(visitor, args[0]);
	
	if (fps == nullptr) {
		return nullptr;
	}
	
	if (fps->type != VALUE_INT) {
		printf("DEBUG RUNTIME ERROR: rl:ClearBackground expects a integer argument\n");
		valueFree(fps);
		return nullptr;
	}
	
	SetTargetFPS(fps->intValue);
	valueFree(fps);
	return valueInit(VALUE_NULL);
}

value_T* builtinRaylibFuncDrawFPS(visitor_T* visitor, ast_T** args, int argsSize) {
	if (argsSize != 2) {
		printf("DEBUG RUNTIME ERROR: rl:DrawFPS expects 2 arguments\n");
		return nullptr;
	}
	
	value_T* posX = visitorVisit(visitor, args[0]);
	value_T* posY = visitorVisit(visitor, args[1]);
	
	if (posX == nullptr || posY == nullptr) {
		return nullptr;
	}
	
	if (posX->type != VALUE_INT || posY->type != VALUE_INT) {
		printf("DEBUG RUNTIME ERROR: rl:DrawFPS expects integer arguments\n");
		valueFree(posX);
		valueFree(posY);
		return nullptr;
	}
	
	DrawFPS(posX->intValue, posY->intValue);
	valueFree(posX);
	valueFree(posY);
	return valueInit(VALUE_NULL);
}

value_T* builtinRaylibFuncClearBackground(visitor_T* visitor, ast_T** args, int argsSize) {
	if (argsSize != 0) {
        printf("DEBUG RUNTIME ERROR: rl:ClearBackground expects 1 argument\n");
        return nullptr;
    }

    ClearBackground(BLACK);

    return valueInit(VALUE_NULL);
}

value_T* builtinRaylibFuncDrawRectangle(visitor_T* visitor, ast_T** args, int argsSize) {
	if (argsSize != 4) {
        printf("DEBUG RUNTIME ERROR: rl:DrawRectangle() expects 5 arguments.\n");
        return nullptr;
    }

    value_T* x = visitorVisit(visitor, args[0]);
    value_T* y = visitorVisit(visitor, args[1]);
    value_T* width = visitorVisit(visitor, args[2]);
    value_T* height = visitorVisit(visitor, args[3]);

    if (x->type != VALUE_INT ||
        y->type != VALUE_INT ||
        width->type != VALUE_INT ||
        height->type != VALUE_INT) {

        printf(
            "DEBUG RUNTIME ERROR: rl:DrawRectangle() expects "
            "(int, int, int, int).\n"
        );

        valueFree(x);
        valueFree(y);
        valueFree(width);
        valueFree(height);

        return nullptr;
    }

    DrawRectangle(
        x->intValue,
        y->intValue,
        width->intValue,
        height->intValue,
        RED
    );

    valueFree(x);
    valueFree(y);
    valueFree(width);
    valueFree(height);

    return valueInit(VALUE_NULL);
}

/*
 * Resolves supported raylib color constants.
 */

void builtinRegisterRaylib(module_T* module) {
	// Types
	moduleRegisterNativeType(module, "Color", sizeof(Color));
	moduleRegisterNativeType(module, "Vector2", sizeof(Vector2));
	moduleRegisterNativeType(module, "Vector3", sizeof(Vector3));
	moduleRegisterNativeType(module, "Rectangle", sizeof(Rectangle));
	
	// Functions
	scopeRegisterNativeFunction(module->scope, "BeginDrawing", builtinRaylibFuncBeginDrawing);
	scopeRegisterNativeFunction(module->scope, "ClearBackground", builtinRaylibFuncClearBackground);
	scopeRegisterNativeFunction(module->scope, "CloseWindow", builtinRaylibFuncCloseWindow);
	scopeRegisterNativeFunction(module->scope, "DrawRectangle", builtinRaylibFuncDrawRectangle);
	scopeRegisterNativeFunction(module->scope, "EndDrawing", builtinRaylibFuncEndDrawing);
	scopeRegisterNativeFunction(module->scope, "InitWindow", builtinRaylibFuncInitWindow);
	scopeRegisterNativeFunction(module->scope, "WindowShouldClose", builtinRaylibFuncWindowShouldClose);
	scopeRegisterNativeFunction(module->scope, "SetTargetFPS", builtinRaylibFuncSetTargetFPS);
	scopeRegisterNativeFunction(module->scope, "DrawFPS", builtinRaylibFuncDrawFPS);
}
