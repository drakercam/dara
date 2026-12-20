
#include "../include/builtin_registry.h"
#include "../include/builtin_functions.h"

#include <raylib.h>

#include "../include/builtin_creation_tools.h"
#include "../include/native_type.h"

#include "../ctools/memory_handling.h"
#include "../ctools/string_handling.h"
#include "../ctools/error_handling.h"

/*  //////////////////////////////////////////////////
 * 	Key Builtin functions for dara raylib integration
 */ //////////////////////////////////////////////////

/*
 * Initializes a Raylib window.
 */
value_T* builtinRaylibFuncInitWindow(visitor_T* visitor, ast_T** args, int argsSize) {
	if (!builtinArgumentsRequireCount(visitor, args, argsSize, 3, "E3003", "rl:InitWindow expects 3 arguments (width, height, title).")) {
		return nullptr;
	}

	value_T* arguments[3] = { nullptr, nullptr, nullptr };
	bool owned[3] = { false, false, false };

	for (int i = 0; i < 3; ++i) {
		arguments[i] = builtinArgumentGetReadOnly(visitor, args[i], &owned[i]);

		if (arguments[i] == nullptr) {
			builtinArgumentsRelease(arguments, owned, 3);
			return nullptr;
		}
	}

	if (!builtinArgumentRequireType(visitor, args[0], arguments[0], VALUE_INT, "E3004", "rl:InitWindow expects an integer width.") ||
		!builtinArgumentRequireType(visitor, args[1], arguments[1], VALUE_INT, "E3004", "rl:InitWindow expects an integer height.") ||
		!builtinArgumentRequireType(visitor, args[2], arguments[2], VALUE_STRING, "E3004", "rl:InitWindow expects a string title.")) {
		builtinArgumentsRelease(arguments, owned, 3);
		return nullptr;
	}

	InitWindow(arguments[0]->intValue, arguments[1]->intValue, arguments[2]->stringValue);

	builtinArgumentsRelease(arguments, owned, 3);
	return valueInit(VALUE_NULL);
}

/*
 * Checks whether the Raylib window should close.
 */
value_T* builtinRaylibFuncWindowShouldClose(visitor_T* visitor, ast_T** args, int argsSize) {
	if (!builtinArgumentsRequireCount(visitor, args, argsSize, 0, "E3003", "rl:WindowShouldClose expects 0 arguments.")) {
		return nullptr;
	}

	value_T* result = valueInit(VALUE_BOOLEAN);

	if (result == nullptr) return nullptr;

	result->booleanValue = WindowShouldClose();

	return result;
}

/*
 * Begins drawing.
 */
value_T* builtinRaylibFuncBeginDrawing(visitor_T* visitor, ast_T** args, int argsSize) {
	if (!builtinArgumentsRequireCount(visitor, args, argsSize, 0, "E3003", "rl:BeginDrawing expects 0 arguments.")) {
		return nullptr;
	}

	BeginDrawing();

	return valueInit(VALUE_NULL);
}

/*
 * Ends drawing.
 */
value_T* builtinRaylibFuncEndDrawing(visitor_T* visitor, ast_T** args, int argsSize) {
	if (!builtinArgumentsRequireCount(visitor, args, argsSize, 0, "E3003", "rl:EndDrawing expects 0 arguments.")) {
		return nullptr;
	}

	EndDrawing();

	return valueInit(VALUE_NULL);
}

/*
 * Closes the Raylib window.
 */
value_T* builtinRaylibFuncCloseWindow(visitor_T* visitor, ast_T** args, int argsSize) {
	if (!builtinArgumentsRequireCount(visitor, args, argsSize, 0, "E3003", "rl:CloseWindow expects 0 arguments.")) {
		return nullptr;
	}

	CloseWindow();

	return valueInit(VALUE_NULL);
}

/*
 * Sets the target frame rate.
 */
value_T* builtinRaylibFuncSetTargetFPS(visitor_T* visitor, ast_T** args, int argsSize) {
	if (!builtinArgumentsRequireCount(visitor, args, argsSize, 1, "E3003", "rl:SetTargetFPS expects 1 integer argument.")) {
		return nullptr;
	}

	bool owned = false;
	value_T* fps = builtinArgumentGetReadOnly(visitor, args[0], &owned);

	if (fps == nullptr) return nullptr;

	if (!builtinArgumentRequireType(visitor, args[0], fps, VALUE_INT, "E3004", "rl:SetTargetFPS expects an integer argument.")) {
		builtinArgumentRelease(fps, owned);
		return nullptr;
	}

	SetTargetFPS(fps->intValue);

	builtinArgumentRelease(fps, owned);
	return valueInit(VALUE_NULL);
}

/*
 * Draws the current frame rate.
 */
value_T* builtinRaylibFuncDrawFPS(visitor_T* visitor, ast_T** args, int argsSize) {
	if (!builtinArgumentsRequireCount(visitor, args, argsSize, 2, "E3003", "rl:DrawFPS expects 2 integer arguments (x, y).")) {
		return nullptr;
	}

	value_T* arguments[2] = { nullptr, nullptr };
	bool owned[2] = { false, false };

	for (int i = 0; i < 2; ++i) {
		arguments[i] = builtinArgumentGetReadOnly(visitor, args[i], &owned[i]);

		if (arguments[i] == nullptr) {
			builtinArgumentsRelease(arguments, owned, 2);
			return nullptr;
		}

		if (!builtinArgumentRequireType(visitor, args[i], arguments[i], VALUE_INT, "E3004", "rl:DrawFPS expects integer arguments.")) {
			builtinArgumentsRelease(arguments, owned, 2);
			return nullptr;
		}
	}

	DrawFPS(arguments[0]->intValue, arguments[1]->intValue);

	builtinArgumentsRelease(arguments, owned, 2);
	return valueInit(VALUE_NULL);
}

/*
 * Clears the background using a Raylib Color.
 */
value_T* builtinRaylibFuncClearBackground(visitor_T* visitor, ast_T** args, int argsSize) {
	if (!builtinArgumentsRequireCount(visitor, args, argsSize, 1, "E3003", "rl:ClearBackground expects 1 Color argument.")) {
		return nullptr;
	}

	bool owned = false;
	value_T* color = builtinArgumentGetReadOnly(visitor, args[0], &owned);

	if (color == nullptr) return nullptr;

	nativeType_T* colorType = moduleRegistryGetNativeType(visitor->modules, "rl:Color");

	if (colorType == nullptr) {
		visitorReportDiagnostic(visitor, args[0], "E3005", "Raylib Color native type is not registered.");
		builtinArgumentRelease(color, owned);
		return nullptr;
	}

	if (!builtinArgumentRequireNativeType(visitor, args[0], color, colorType, "E3006", "rl:ClearBackground expects a rl:Color argument.")) {
		builtinArgumentRelease(color, owned);
		return nullptr;
	}

	ClearBackground(*(Color*)color->nativeValue.data);

	builtinArgumentRelease(color, owned);
	return valueInit(VALUE_NULL);
}

/*
 * Draws a rectangle using a Raylib Color.
 */
value_T* builtinRaylibFuncDrawRectangle(visitor_T* visitor, ast_T** args, int argsSize) {
	if (!builtinArgumentsRequireCount(visitor, args, argsSize, 5, "E3003", "rl:DrawRectangle expects 5 arguments (x, y, width, height, color).")) {
		return nullptr;
	}

	value_T* arguments[5] = { nullptr, nullptr, nullptr, nullptr, nullptr };
	bool owned[5] = { false, false, false, false, false };

	for (int i = 0; i < 5; ++i) {
		arguments[i] = builtinArgumentGetReadOnly(visitor, args[i], &owned[i]);

		if (arguments[i] == nullptr) {
			builtinArgumentsRelease(arguments, owned, 5);
			return nullptr;
		}
	}

	for (int i = 0; i < 4; ++i) {
		if (!builtinArgumentRequireType(visitor, args[i], arguments[i], VALUE_INT, "E3004", "rl:DrawRectangle expects integer position and size arguments.")) {
			builtinArgumentsRelease(arguments, owned, 5);
			return nullptr;
		}
	}

	nativeType_T* colorType = moduleRegistryGetNativeType(visitor->modules, "rl:Color");

	if (colorType == nullptr) {
		visitorReportDiagnostic(visitor, args[4], "E3005", "Raylib Color native type is not registered.");
		builtinArgumentsRelease(arguments, owned, 5);
		return nullptr;
	}

	if (!builtinArgumentRequireNativeType(visitor, args[4], arguments[4], colorType, "E3006", "rl:DrawRectangle expects a rl:Color as its fifth argument.")) {
		builtinArgumentsRelease(arguments, owned, 5);
		return nullptr;
	}

	DrawRectangle(
		arguments[0]->intValue,
		arguments[1]->intValue,
		arguments[2]->intValue,
		arguments[3]->intValue,
		*(Color*)arguments[4]->nativeValue.data
	);

	builtinArgumentsRelease(arguments, owned, 5);
	return valueInit(VALUE_NULL);
}

/*
 * Copies a Raylib Color.
 */
static void* builtinRaylibColorCopy(const void* data) {
	IF_NULLPTR_RETURN_RESULT(data, "Color data is nullptr.", nullptr);

	Color* copy = Memory_new(Color);
	IF_NULLPTR_RETURN_RESULT(copy, "Failed to allocate Color copy.", nullptr);

	Memory_copy(copy, data, sizeof(Color));

	return copy;
}

/*
 * Retrieves a Color component as a Dara integer.
 */
static value_T* builtinRaylibColorGetField(const void* data, const char* name) {
	IF_NULLPTR_RETURN_RESULT(data, "Color data is nullptr.", nullptr);
	IF_NULLPTR_RETURN_RESULT(name, "Color field name is nullptr.", nullptr);

	const Color* color = data;

	if (String_compare(name, "r")) return valueInitInt(color->r);
	if (String_compare(name, "g")) return valueInitInt(color->g);
	if (String_compare(name, "b")) return valueInitInt(color->b);
	if (String_compare(name, "a")) return valueInitInt(color->a);

	return nullptr;
}

/*
 * Updates a Color component using a Dara integer.
 */
static bool builtinRaylibColorSetField(void* data, const char* name, const value_T* value) {
	IF_NULLPTR_RETURN_RESULT(data, "Color data is nullptr.", false);
	IF_NULLPTR_RETURN_RESULT(name, "Color field name is nullptr.", false);
	IF_NULLPTR_RETURN_RESULT(value, "Color field value is nullptr.", false);

	if (value->type != VALUE_INT || value->intValue < 0 || value->intValue > 255) {
		return false;
	}

	Color* color = data;
	unsigned char component = (unsigned char)value->intValue;

	if (String_compare(name, "r")) { color->r = component; return true; }
	if (String_compare(name, "g")) { color->g = component; return true; }
	if (String_compare(name, "b")) { color->b = component; return true; }
	if (String_compare(name, "a")) { color->a = component; return true; }

	return false;
}

/*
 * Constructs a Raylib Color from four integer arguments.
 */
static value_T* builtinRaylibColorConstruct(visitor_T* visitor, const ast_T* node) {
	if (node->typeConstructorFieldsSize > 0) {
		visitorReportDiagnostic(visitor, (ast_T*)node, "E3005", "rl:Color currently expects positional arguments.");
		return nullptr;
	}

	if (!builtinArgumentsRequireCount(visitor, node->typeConstructorArguments, node->typeConstructorArgumentsSize, 4, "E3005", "rl:Color expects 4 arguments (r, g, b, a).")) {
		return nullptr;
	}

	value_T* arguments[4] = { nullptr, nullptr, nullptr, nullptr };
	bool owned[4] = { false, false, false, false };

	for (int i = 0; i < 4; ++i) {
		arguments[i] = builtinArgumentGetReadOnly(visitor, node->typeConstructorArguments[i], &owned[i]);

		if (arguments[i] == nullptr) {
			builtinArgumentsRelease(arguments, owned, 4);
			return nullptr;
		}

		if (!builtinArgumentRequireType(visitor, node->typeConstructorArguments[i], arguments[i], VALUE_INT, "E3006", "rl:Color expects integer components.")) {
			builtinArgumentsRelease(arguments, owned, 4);
			return nullptr;
		}

		if (arguments[i]->intValue < 0 || arguments[i]->intValue > 255) {
			visitorReportDiagnostic(visitor, node->typeConstructorArguments[i], "E3007", "Color components must be between 0 and 255.");
			builtinArgumentsRelease(arguments, owned, 4);
			return nullptr;
		}
	}

	Color color = { (unsigned char)arguments[0]->intValue, (unsigned char)arguments[1]->intValue, (unsigned char)arguments[2]->intValue, (unsigned char)arguments[3]->intValue };
	builtinArgumentsRelease(arguments, owned, 4);

	nativeType_T* type = moduleRegistryGetNativeType(visitor->modules, node->typeConstructorName);
	IF_NULLPTR_RETURN_RESULT(type, "Raylib Color native type is not registered.", nullptr);

	return valueInitNative(type, &color);
}

/*
 * Registers the Raylib Color native type.
 */
static void builtinRegisterRaylibColor(module_T* module) {
	nativeType_T* type = moduleRegisterNativeType(module, "Color", sizeof(Color));

	IF_NULLPTR_RETURN(type, "Failed to register Raylib Color native type.");

	type->copy = builtinRaylibColorCopy;
	type->getField = builtinRaylibColorGetField;
	type->setField = builtinRaylibColorSetField;
	type->construct = builtinRaylibColorConstruct;
}

/*
 * Copies a Raylib Rectangle.
 */
static void* builtinRaylibRectangleCopy(const void* data) {
	IF_NULLPTR_RETURN_RESULT(data, "Rectangle data is nullptr.", nullptr);

	Rectangle* copy = Memory_new(Rectangle);
	IF_NULLPTR_RETURN_RESULT(copy, "Failed to allocate Rectangle copy.", nullptr);

	Memory_copy(copy, data, sizeof(Rectangle));

	return copy;
}

/*
 * Retrieves a Rectangle component as a Dara integer.
 */
static value_T* builtinRaylibRectangleGetField(const void* data, const char* name) {
	IF_NULLPTR_RETURN_RESULT(data, "Rectangle data is nullptr.", nullptr);
	IF_NULLPTR_RETURN_RESULT(name, "Rectangle field name is nullptr.", nullptr);

	const Rectangle* rect = data;

	if (String_compare(name, "x")) return valueInitInt(rect->x);
	if (String_compare(name, "y")) return valueInitInt(rect->y);
	if (String_compare(name, "width")) return valueInitInt(rect->width);
	if (String_compare(name, "height")) return valueInitInt(rect->height);

	return nullptr;
}

/*
 * Updates a Rectangle component using a Dara integer.
 */
static bool builtinRaylibRectangleSetField(void* data, const char* name, const value_T* value) {
	IF_NULLPTR_RETURN_RESULT(data, "Rectangle data is nullptr.", false);
	IF_NULLPTR_RETURN_RESULT(name, "Rectangle field name is nullptr.", false);
	IF_NULLPTR_RETURN_RESULT(value, "Rectangle field value is nullptr.", false);

	if (value->type != VALUE_INT) {
		return false;
	}

	Rectangle* rect = data;
	int component = (int)value->intValue;

	if (String_compare(name, "x")) { rect->x= component; return true; }
	if (String_compare(name, "y")) { rect->y = component; return true; }
	if (String_compare(name, "width")) { rect->width = component; return true; }
	if (String_compare(name, "height")) { rect->height = component; return true; }

	return false;
}

/*
 * Constructs a Raylib Rectangle from four integer arguments.
 */
static value_T* builtinRaylibRectangleConstruct(visitor_T* visitor, const ast_T* node) {
	if (node->typeConstructorFieldsSize > 0) {
		visitorReportDiagnostic(visitor, (ast_T*)node, "E3005", "rl:Rectangle currently expects positional arguments.");
		return nullptr;
	}

	if (!builtinArgumentsRequireCount(visitor, node->typeConstructorArguments, node->typeConstructorArgumentsSize, 4, "E3005", "rl:Rectangle expects 4 arguments (x, y, width, height).")) {
		return nullptr;
	}

	value_T* arguments[4] = { nullptr, nullptr, nullptr, nullptr };
	bool owned[4] = { false, false, false, false };

	for (int i = 0; i < 4; ++i) {
		arguments[i] = builtinArgumentGetReadOnly(visitor, node->typeConstructorArguments[i], &owned[i]);

		if (arguments[i] == nullptr) {
			builtinArgumentsRelease(arguments, owned, 4);
			return nullptr;
		}

		if (!builtinArgumentRequireType(visitor, node->typeConstructorArguments[i], arguments[i], VALUE_INT, "E3006", "rl:Rectangle expects integer components.")) {
			builtinArgumentsRelease(arguments, owned, 4);
			return nullptr;
		}
	}
	
	Rectangle rect = { (int)arguments[0]->intValue, (int)arguments[1]->intValue, (int)arguments[2]->intValue, (int)arguments[3]->intValue };
	builtinArgumentsRelease(arguments, owned, 4);

	nativeType_T* type = moduleRegistryGetNativeType(visitor->modules, node->typeConstructorName);
	IF_NULLPTR_RETURN_RESULT(type, "Raylib Rectangle native type is not registered.", nullptr);

	return valueInitNative(type, &rect);
}

/*
 * Registers the Raylib Color native type.
 */
static void builtinRegisterRaylibRectangle(module_T* module) {
	nativeType_T* type = moduleRegisterNativeType(module, "Rectangle", sizeof(Rectangle));

	IF_NULLPTR_RETURN(type, "Failed to register Raylib Color native type.");

	type->copy = builtinRaylibRectangleCopy;
	type->getField = builtinRaylibRectangleGetField;
	type->setField = builtinRaylibRectangleSetField;
	type->construct = builtinRaylibRectangleConstruct;
}

/*
 * Registers Raylib native types and functions.
 */
void builtinRegisterRaylib(module_T* module) {
	// Types
	builtinRegisterRaylibColor(module);
	builtinRegisterRaylibRectangle(module);
	moduleRegisterNativeType(module, "Vector2", sizeof(Vector2));
	moduleRegisterNativeType(module, "Vector3", sizeof(Vector3));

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
