
#include "../include/builtin_registry.h"
#include "../include/builtin_functions.h"
#include "../include/native_type.h"
#include "../include/visitor.h"
#include "../include/array.h"
#include "../include/builtin_creation_tools.h"

#include <stdint.h>
#include <stddef.h>

#include "../ctools/string_handling.h"
#include "../ctools/memory_handling.h"
#include "../ctools/error_handling.h"

/*
 * Returns the underlying array data from a native array value.
 */
static array_T* arrayGetData(const value_T* value) {
	if (!value || value->type != VALUE_NATIVE) {
		return nullptr;
	}

	if (!value->nativeValue.type || !String_compare(value->nativeValue.type->name, "array")) {
		return nullptr;
	}

	return value->nativeValue.data;
}

void arrayFree(array_T* array) {
	IF_NULLPTR_RETURN(array, "Array is null");

	for (size_t i = 0; i < array->size; ++i) {
		valueFree(array->elements[i]);
	}

	Memory_free(array->elements);
	Memory_free(array->elementTypeName);
	Memory_free(array);
}

static array_T* arrayCopy(const array_T* source) {
	IF_NULLPTR_RETURN_RESULT(source, "Source array is nullptr.", nullptr);

	array_T* copy = Memory_new_zero(array_T);

	IF_NULLPTR_RETURN_RESULT(copy, "Failed to allocate array copy.", nullptr);

	copy->capacity = source->capacity;
	copy->elementType = source->elementType;

	if (source->elementTypeName) {
		size_t nameLength = String_length(source->elementTypeName);

		copy->elementTypeName = Memory_alloc(char, nameLength + 1);

		if (!copy->elementTypeName) {
			Memory_free(copy);
			return nullptr;
		}

		Memory_copy_array(copy->elementTypeName, source->elementTypeName, char, nameLength + 1);
	}

	if (copy->capacity > 0) {
		copy->elements = Memory_alloc_zero(value_T*, copy->capacity);

		if (!copy->elements) {
			Memory_free(copy->elementTypeName);
			Memory_free(copy);
			return nullptr;
		}
	}

	for (size_t i = 0; i < source->size; ++i) {
		copy->elements[i] = valueCopy(source->elements[i]);

		if (!copy->elements[i]) {
			arrayFree(copy);
			return nullptr;
		}

		copy->size++;
	}

	return copy;
}

/*
 * Checks whether a value is compatible with an array's element type.
 */
static bool arrayElementMatchesType(const array_T* array, const value_T* value) {
	if (!array || !value) {
		return false;
	}

	// "auto" arrays accept any value type.
	if (array->elementType == VALUE_NULL) {
		return true;
	}

	// The runtime value must match the expected value category.
	if (array->elementType != value->type) {
		return false;
	}

	// Generic construct arrays accept any construct type.
	if (array->elementType == VALUE_CONSTRUCT) {
		if (String_compare(array->elementTypeName, "construct")) {
			return true;
		}

		// Named construct arrays only accept their own type.
		if (!value->constructValue.name) {
			return false;
		}

		return String_compare(array->elementTypeName, value->constructValue.name);
	}

	return true;
}

/*
 * Creates a new array with the same element type as its source.
 * Capacity is at least one, even for an empty carved range.
 */
static array_T* arrayCreateLike(const array_T* source, size_t capacity) {
	if (!source) {
		return nullptr;
	}

	if (capacity == 0) {
		capacity = 1;
	}

	array_T* result = Memory_new_zero(array_T);

	if (!result) {
		return nullptr;
	}

	result->elements = Memory_alloc_zero(value_T*, capacity);

	if (!result->elements) {
		Memory_free(result);
		return nullptr;
	}

	if (source->elementTypeName) {
		size_t typeNameLength = String_length(source->elementTypeName);

		result->elementTypeName = Memory_alloc_zero(char, typeNameLength + 1);

		if (!result->elementTypeName) {
			Memory_free(result->elements);
			Memory_free(result);
			return nullptr;
		}

		Memory_copy_array(result->elementTypeName, source->elementTypeName, char, typeNameLength + 1);
	}

	result->elementType = source->elementType;
	result->capacity = capacity;

	return result;
}

/*
 * Evaluates an index expression and rejects non-integer or negative
 * indices. Bounds against a particular array are checked separately.
 */
static bool arrayEvaluateIndex(visitor_T* visitor, ast_T* node, size_t* index) {
	value_T* value = visitorVisit(visitor, node);

	if (!value) {
		return false;
	}

	if (value->type != VALUE_INT) {
		visitorReportDiagnostic(visitor, node, "E2041", "Array index must be an integer.");

		valueFree(value);
		return false;
	}

	if (value->intValue < 0) {
		visitorReportDiagnostic(visitor, node, "E2042", "Array index cannot be negative.");

		valueFree(value);
		return false;
	}

	*index = (size_t)value->intValue;

	valueFree(value);
	return true;
}

/*
 * Multiplies an array's capacity by the specified growth factor.
 * Existing elements are preserved, and new slots are initialized to nullptr.
 */
static bool arrayGrowCapacity(array_T* array, size_t factor) {
	if (!array || factor < 2) {
		return false;
	}

	if (array->capacity > SIZE_MAX / factor) {
		return false;
	}

	size_t newCapacity = array->capacity * factor;

	if (newCapacity > SIZE_MAX / sizeof(value_T*)) {
		return false;
	}

	value_T** elements = Memory_realloc(array->elements, newCapacity);

	if (!elements) {
		return false;
	}

	Memory_set(
		elements + array->capacity,
		0,
		(newCapacity - array->capacity) * sizeof(value_T*)
	);

	array->elements = elements;
	array->capacity = newCapacity;

	return true;
}

/*
 * Resolves an array argument without copying existing variables or fields.
 *
 * Variable and member-access arguments borrow their stored value.
 * Other expressions are evaluated normally and produce owned temporaries.
 *
 * The caller must only free the returned value when *owned is true.
 */
static value_T* arrayGetReadOnlyArgument(visitor_T* visitor, ast_T* node, bool* owned) {
	value_T* value = builtinArgumentGetReadOnly(visitor, node, owned);

	if (!value) {
		return nullptr;
	}

	if (!arrayGetData(value)) {
		visitorReportDiagnostic(visitor, node, "E2006", "Array operation requires a valid array argument.");

		builtinArgumentRelease(value, *owned);
		*owned = false;

		return nullptr;
	}

	return value;
}

/*
 * Resolves a mutable array argument to its actual stored value.
 * This avoids modifying the temporary copy returned by variable lookup.
 */
static value_T* arrayGetMutableArgument(visitor_T* visitor, ast_T* node) {
	value_T* value = builtinArgumentGetMutable(
		visitor,
		node,
		"E2043",
		"Array mutation requires an assignable array variable or field.",
		"E2050",
		"Cannot modify an array through a constant variable."
	);

	if (!value) {
		return nullptr;
	}

	if (!arrayGetData(value)) {
		visitorReportDiagnostic(visitor, node, "E2006", "Array operation requires a valid array argument.");
		return nullptr;
	}

	return value;
}

/*
 * Checks whether a builtin received the expected number of arguments.
 */
static bool arrayValidateArgumentCount(visitor_T* visitor, ast_T** args, int argsSize, int expected) {
	return builtinArgumentsRequireCount(
		visitor,
		args,
		argsSize,
		expected,
		"E2005",
		"Incorrect number of arguments for array operation."
	);
}

value_T* builtinFunctionArraySize(visitor_T* visitor, ast_T** args, int argsSize) {
	if (!arrayValidateArgumentCount(visitor, args, argsSize, 1)) {
		return nullptr;
	}

	bool argumentOwned;

	value_T* argument = arrayGetReadOnlyArgument(visitor, args[0], &argumentOwned);

	if (!argument) {
		return nullptr;
	}

	size_t size = arrayGetData(argument)->size;
	builtinArgumentRelease(argument, argumentOwned);

	if (size > (size_t)INT64_MAX) {
		visitorReportDiagnostic(visitor, args[0], "E2007", "Array size exceeds supported integer range.");
		return nullptr;
	}

	return valueInitInt((int64_t)size);
}

value_T* builtinFunctionArrayCapacity(visitor_T* visitor, ast_T** args, int argsSize) {
	if (!arrayValidateArgumentCount(visitor, args, argsSize, 1)) {
		return nullptr;
	}

	bool argumentOwned;

	value_T* argument = arrayGetReadOnlyArgument(visitor, args[0], &argumentOwned);

	if (!argument) {
		return nullptr;
	}

	size_t capacity = arrayGetData(argument)->capacity;
	builtinArgumentRelease(argument, argumentOwned);

	if (capacity > (size_t)INT64_MAX) {
		visitorReportDiagnostic(visitor, args[0], "E2007", "Array capacity exceeds supported integer range.");
		return nullptr;
	}

	return valueInitInt((int64_t)capacity);
}

value_T* builtinFunctionArrayAdd(visitor_T* visitor, ast_T** args, int argsSize) {
	if (!arrayValidateArgumentCount(visitor, args, argsSize, 2)) {
		return nullptr;
	}

	value_T* argument = arrayGetMutableArgument(visitor, args[0]);

	if (!argument) {
		return nullptr;
	}

	array_T* array = arrayGetData(argument);

	value_T* value = visitorVisit(visitor, args[1]);

	if (!value) {
		return nullptr;
	}

	if (!arrayElementMatchesType(array, value)) {
		visitorReportDiagnostic(visitor, args[0], "E2044", "Value type does not match the array element type.");

		valueFree(value);
		return nullptr;
	}

	if (array->size >= array->capacity) {
		visitorReportDiagnostic(visitor, args[0], "E2045", "Array capacity exceeded.");

		valueFree(value);
		return nullptr;
	}

	value_T* copy = valueCopy(value);
	valueFree(value);

	if (!copy) {
		visitorReportDiagnostic(visitor, args[0], "E2004", "Failed to copy array element.");
		return nullptr;
	}

	array->elements[array->size] = copy;
	array->size++;

	return valueInit(VALUE_NULL);
}

value_T* builtinFunctionArrayAt(visitor_T* visitor, ast_T** args, int argsSize) {
	if (!arrayValidateArgumentCount(visitor, args, argsSize, 2)) {
		return nullptr;
	}

	bool argumentOwned;

	value_T* argument = arrayGetReadOnlyArgument(visitor, args[0], &argumentOwned);

	if (!argument) {
		return nullptr;
	}

	array_T* array = arrayGetData(argument);

	size_t index;

	if (!arrayEvaluateIndex(visitor, args[1], &index)) {
		builtinArgumentRelease(argument, argumentOwned);
		return nullptr;
	}

	if (index >= array->size) {
		visitorReportDiagnostic(visitor, args[0], "E2046", "Array index is out of bounds.");

		builtinArgumentRelease(argument, argumentOwned);
		return nullptr;
	}

	value_T* result = valueCopy(array->elements[index]);

	builtinArgumentRelease(argument, argumentOwned);

	if (!result) {
		visitorReportDiagnostic(visitor, args[0], "E2004", "Failed to copy array element.");
	}

	return result;
}

value_T* builtinFunctionArrayCarve(visitor_T* visitor, ast_T** args, int argsSize) {
	if (!arrayValidateArgumentCount(visitor, args, argsSize, 3)) {
		return nullptr;
	}

	bool argumentOwned;

	value_T* argument = arrayGetReadOnlyArgument(visitor, args[0], &argumentOwned);

	if (!argument) {
		return nullptr;
	}

	array_T* array = arrayGetData(argument);

	size_t start;
	size_t end;

	if (!arrayEvaluateIndex(visitor, args[1], &start)) {
		builtinArgumentRelease(argument, argumentOwned);
		return nullptr;
	}

	if (!arrayEvaluateIndex(visitor, args[2], &end)) {
		builtinArgumentRelease(argument, argumentOwned);
		return nullptr;
	}

	if (start > end || end > array->size) {
		visitorReportDiagnostic(visitor, args[0], "E2047", "Invalid array range for carve.");

		builtinArgumentRelease(argument, argumentOwned);
		return nullptr;
	}

	size_t count = end - start;

	array_T* carved = arrayCreateLike(array, count);

	if (!carved) {
		visitorReportDiagnostic(visitor, args[0], "E2004", "Failed to allocate carved array.");

		builtinArgumentRelease(argument, argumentOwned);
		return nullptr;
	}

	for (size_t i = 0; i < count; i++) {
		carved->elements[i] = valueCopy(array->elements[start + i]);

		if (!carved->elements[i]) {
			arrayFree(carved);

			visitorReportDiagnostic(visitor, args[0], "E2004", "Failed to copy an element while carving an array.");

			builtinArgumentRelease(argument, argumentOwned);
			return nullptr;
		}

		carved->size++;
	}

	value_T* result = valueInitNative(
		moduleGetNativeType(moduleRegistryGet(visitor->modules, "std:array"), "array"),
		carved
	);

	arrayFree(carved);
	builtinArgumentRelease(argument, argumentOwned);

	if (!result) {
		visitorReportDiagnostic(visitor, args[0], "E2004", "Failed to create carved array.");
	}

	return result;
}

value_T* builtinFunctionArrayMend(visitor_T* visitor, ast_T** args, int argsSize) {
	if (!arrayValidateArgumentCount(visitor, args, argsSize, 4)) {
		return nullptr;
	}

	value_T* destinationValue = arrayGetMutableArgument(visitor, args[0]);

	if (!destinationValue) {
		return nullptr;
	}

	array_T* destination = arrayGetData(destinationValue);

	bool sourceOwned;

	value_T* sourceValue = arrayGetReadOnlyArgument(visitor, args[1], &sourceOwned);

	if (!sourceValue) {
		return nullptr;
	}

	array_T* source = arrayGetData(sourceValue);

	size_t start;
	size_t end;

	if (!arrayEvaluateIndex(visitor, args[2], &start)) {
		builtinArgumentRelease(sourceValue, sourceOwned);
		return nullptr;
	}

	if (!arrayEvaluateIndex(visitor, args[3], &end)) {
		builtinArgumentRelease(sourceValue, sourceOwned);
		return nullptr;
	}

	if (start > end || end > source->size) {
		visitorReportDiagnostic(visitor, args[0], "E2047", "Invalid array range for mend.");

		builtinArgumentRelease(sourceValue, sourceOwned);
		return nullptr;
	}

	size_t count = end - start;

	if (count > destination->capacity - destination->size) {
		visitorReportDiagnostic(visitor, args[0], "E2045", "Array capacity exceeded.");

		builtinArgumentRelease(sourceValue, sourceOwned);
		return nullptr;
	}

	for (size_t i = start; i < end; i++) {
		if (!arrayElementMatchesType(destination, source->elements[i])) {
			visitorReportDiagnostic(visitor, args[0], "E2044", "Source element type does not match the destination array type.");

			builtinArgumentRelease(sourceValue, sourceOwned);
			return nullptr;
		}
	}

	/*
	 * Copy into temporary storage first.
	 * This also makes mend(array, array, start, end) safe.
	 */
	value_T** copies = Memory_alloc_zero(value_T*, count ? count : 1);

	if (!copies) {
		visitorReportDiagnostic(visitor, args[0], "E2004", "Failed to allocate array elements.");

		builtinArgumentRelease(sourceValue, sourceOwned);
		return nullptr;
	}

	for (size_t i = 0; i < count; i++) {
		copies[i] = valueCopy(source->elements[start + i]);

		if (!copies[i]) {
			for (size_t j = 0; j < i; j++) {
				valueFree(copies[j]);
			}

			Memory_free(copies);

			visitorReportDiagnostic(visitor, args[0], "E2004", "Failed to copy elements while appending an array range.");

			builtinArgumentRelease(sourceValue, sourceOwned);
			return nullptr;
		}
	}

	for (size_t i = 0; i < count; i++) {
		destination->elements[destination->size + i] = copies[i];
	}

	destination->size += count;

	Memory_free(copies);
	builtinArgumentRelease(sourceValue, sourceOwned);

	return valueInit(VALUE_NULL);
}

value_T* builtinFunctionArrayErase(visitor_T* visitor, ast_T** args, int argsSize) {
	if (!arrayValidateArgumentCount(visitor, args, argsSize, 2)) {
		return nullptr;
	}

	value_T* argument = arrayGetMutableArgument(visitor, args[0]);

	if (!argument) {
		return nullptr;
	}

	array_T* array = arrayGetData(argument);

	size_t index;

	if (!arrayEvaluateIndex(visitor, args[1], &index)) {
		return nullptr;
	}

	if (index >= array->size) {
		visitorReportDiagnostic(visitor, args[0], "E2046", "Array index is out of bounds.");
		return nullptr;
	}

	valueFree(array->elements[index]);

	for (size_t i = index; i + 1 < array->size; i++) {
		array->elements[i] = array->elements[i + 1];
	}

	array->size--;
	array->elements[array->size] = nullptr;

	return valueInit(VALUE_NULL);
}

value_T* builtinFunctionArrayGrow(visitor_T* visitor, ast_T** args, int argsSize) {
	if (!arrayValidateArgumentCount(visitor, args, argsSize, 2)) {
		return nullptr;
	}

	value_T* argument = arrayGetMutableArgument(visitor, args[0]);

	if (!argument) {
		return nullptr;
	}

	array_T* array = arrayGetData(argument);

	value_T* factorValue = visitorVisit(visitor, args[1]);

	if (!factorValue) {
		return nullptr;
	}

	if (factorValue->type != VALUE_INT || factorValue->intValue < 2) {
		visitorReportDiagnostic(visitor, args[0], "E2048", "Array growth factor must be an integer greater than or equal to two.");

		valueFree(factorValue);
		return nullptr;
	}

	size_t factor = (size_t)factorValue->intValue;

	valueFree(factorValue);

	if (!arrayGrowCapacity(array, factor)) {
		visitorReportDiagnostic(visitor, args[0], "E2004", "Failed to grow array or requested capacity is too large.");
		return nullptr;
	}

	return valueInit(VALUE_NULL);
}

static void* arrayNativeCopy(const void* data) {
	return arrayCopy(data);
}

static void arrayNativeDestroy(void* data) {
	arrayFree(data);
}

void builtinRegisterArray(module_T* module) {
	IF_NULLPTR_RETURN(module, "Cannot register array functions into a nullptr module");

	nativeType_T* arrayType = moduleRegisterNativeType(module, "array", sizeof(array_T));

	if (!arrayType) {
		return;
	}

	arrayType->copy = arrayNativeCopy;
	arrayType->destroy = arrayNativeDestroy;
	arrayType->construct = visitorConstructNativeArray;

	scopeRegisterNativeFunction(module->scope, "size", builtinFunctionArraySize);
	scopeRegisterNativeFunction(module->scope, "capacity", builtinFunctionArrayCapacity);
	scopeRegisterNativeFunction(module->scope, "add", builtinFunctionArrayAdd);
	scopeRegisterNativeFunction(module->scope, "at", builtinFunctionArrayAt);
	scopeRegisterNativeFunction(module->scope, "carve", builtinFunctionArrayCarve);
	scopeRegisterNativeFunction(module->scope, "mend", builtinFunctionArrayMend);
	scopeRegisterNativeFunction(module->scope, "erase", builtinFunctionArrayErase);
	scopeRegisterNativeFunction(module->scope, "grow", builtinFunctionArrayGrow);
}
