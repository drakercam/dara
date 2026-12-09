#include "include/builtin_functions.h"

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
		return (void*)0;
	}

	// we expect a width, length, and title for the function call
	value_T* width = visitorVisit(visitor, args[0]);
	if (width == (void*)0) {
		return (void*)0;
	}
	value_T* height = visitorVisit(visitor, args[1]);
	if (height == (void*)0) {
		valueFree(width);
		return (void*)0;
	}
	value_T* title = visitorVisit(visitor, args[2]);
	if (title == (void*)0) {
		valueFree(width);
		valueFree(height);
		return (void*)0;
	}

	if (width->type != VALUE_INT || height->type != VALUE_INT || title->type != VALUE_STRING) {
		visitorReportDiagnostic(visitor, args[0], "E3004", "rl:InitWindow expects (int, int, string)");
		valueFree(width);
        valueFree(height);
        valueFree(title);
		
		return (void*)0;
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
		return (void*)0;
	}
	
	value_T* result = valueInit(VALUE_BOOLEAN);
    result->booleanValue = WindowShouldClose();

    return result;
}

value_T* builtinRaylibFuncBeginDrawing(visitor_T* visitor, ast_T** args, int argsSize) {
	if (argsSize != 0) {
        printf("DEBUG RUNTIME ERROR: rl:BeginDrawing expects 0 arguments\n");
        return (void*)0;
    }

    BeginDrawing();

    return valueInit(VALUE_NULL);
}

value_T* builtinRaylibFuncEndDrawing(visitor_T* visitor, ast_T** args, int argsSize) {
	if (argsSize != 0) {
        printf("DEBUG RUNTIME ERROR: rl:EndDrawing expects 0 arguments\n");
        return (void*)0;
    }

    EndDrawing();

    return valueInit(VALUE_NULL);
}

value_T* builtinRaylibFuncCloseWindow(visitor_T* visitor, ast_T** args, int argsSize) {
	if (argsSize != 0) {
        printf("DEBUG RUNTIME ERROR: rl:CloseWindow expects 0 arguments\n");
        return (void*)0;
    }

    CloseWindow();

    return valueInit(VALUE_NULL);
}

value_T* builtinRaylibFuncSetTargetFPS(visitor_T* visitor, ast_T** args, int argsSize) {
	if (argsSize != 1) {
		printf("DEBUG RUNTIME ERROR: rl:SetTargetFPS expects 1 argument\n");
		return NULL;
	}
	
	value_T* fps = visitorVisit(visitor, args[0]);
	
	if (fps == NULL) {
		return NULL;
	}
	
	if (fps->type != VALUE_INT) {
		printf("DEBUG RUNTIME ERROR: rl:ClearBackground expects a integer argument\n");
		valueFree(fps);
		return NULL;
	}
	
	SetTargetFPS(fps->intValue);
	valueFree(fps);
	return valueInit(VALUE_NULL);
}

value_T* builtinRaylibFuncDrawFPS(visitor_T* visitor, ast_T** args, int argsSize) {
	if (argsSize != 2) {
		printf("DEBUG RUNTIME ERROR: rl:DrawFPS expects 2 arguments\n");
		return NULL;
	}
	
	value_T* posX = visitorVisit(visitor, args[0]);
	value_T* posY = visitorVisit(visitor, args[1]);
	
	if (posX == NULL || posY == NULL) {
		return NULL;
	}
	
	if (posX->type != VALUE_INT || posY->type != VALUE_INT) {
		printf("DEBUG RUNTIME ERROR: rl:DrawFPS expects integer arguments\n");
		valueFree(posX);
		valueFree(posY);
		return NULL;
	}
	
	DrawFPS(posX->intValue, posY->intValue);
	valueFree(posX);
	valueFree(posY);
	return valueInit(VALUE_NULL);
}

value_T* builtinRaylibFuncClearBackground(visitor_T* visitor, ast_T** args, int argsSize) {
	if (argsSize != 1) {
        printf("DEBUG RUNTIME ERROR: rl:ClearBackground expects 1 argument\n");
        return (void*)0;
    }

    value_T* color = visitorVisit(visitor, args[0]);

    if (color == (void*)0) {
        return (void*)0;
    }

    if (color->type != VALUE_COLOR) {
        printf("DEBUG RUNTIME ERROR: rl:ClearBackground expects a color argument\n");
        valueFree(color);
        return (void*)0;
    }

    ClearBackground((Color) {
        color->colorValue.r,
        color->colorValue.g,
        color->colorValue.b,
        color->colorValue.a
    });

    valueFree(color);

    return valueInit(VALUE_NULL);
}

value_T* builtinRaylibFuncDrawRectangle(visitor_T* visitor, ast_T** args, int argsSize) {
	if (argsSize != 5) {
        printf("DEBUG RUNTIME ERROR: rl:DrawRectangle() expects 5 arguments.\n");
        return (void*)0;
    }

    value_T* x = visitorVisit(visitor, args[0]);
    value_T* y = visitorVisit(visitor, args[1]);
    value_T* width = visitorVisit(visitor, args[2]);
    value_T* height = visitorVisit(visitor, args[3]);
    value_T* color = visitorVisit(visitor, args[4]);

    if (x->type != VALUE_INT ||
        y->type != VALUE_INT ||
        width->type != VALUE_INT ||
        height->type != VALUE_INT ||
        color->type != VALUE_COLOR) {

        printf(
            "DEBUG RUNTIME ERROR: rl:DrawRectangle() expects "
            "(int, int, int, int, color).\n"
        );

        valueFree(x);
        valueFree(y);
        valueFree(width);
        valueFree(height);
        valueFree(color);

        return (void*)0;
    }

    Color raylibColor = {
        color->colorValue.r,
        color->colorValue.g,
        color->colorValue.b,
        color->colorValue.a
    };

    DrawRectangle(
        x->intValue,
        y->intValue,
        width->intValue,
        height->intValue,
        raylibColor
    );

    valueFree(x);
    valueFree(y);
    valueFree(width);
    valueFree(height);
    valueFree(color);

    return valueInit(VALUE_NULL);
}

/*
 * Resolves supported raylib color constants.
 */
value_T* builtinRaylibGetConstant(const char* name) {
    if (strcmp(name, "rl:WHITE") == 0) {
        return valueInitColor(255, 255, 255, 255);
    }

    if (strcmp(name, "rl:BLUE") == 0) {
        return valueInitColor(0, 121, 241, 255);
    }

    if (strcmp(name, "rl:BLACK") == 0) {
        return valueInitColor(0, 0, 0, 255);
    }

    if (strcmp(name, "rl:RED") == 0) {
        return valueInitColor(230, 41, 55, 255);
    }

    if (strcmp(name, "rl:GREEN") == 0) {
        return valueInitColor(0, 228, 48, 255);
    }

    return (void*)0;
}
