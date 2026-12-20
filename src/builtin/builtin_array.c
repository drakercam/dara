#include "../include/builtin_registry.h"
#include "../include/builtin_functions.h"
#include "../include/native_type.h"
#include "../include/visitor.h"
#include "../include/array.h"

#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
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

	if (!value->nativeValue.type ||
		strcmp(value->nativeValue.type->name, "array") != 0) {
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

	copy->size = source->size;
	copy->capacity = source->capacity;
	copy->elementType = source->elementType;

	if (source->elementTypeName != nullptr) {
		size_t nameLength = String_length(source->elementTypeName);
		copy->elementTypeName = Memory_alloc(char, nameLength + 1);

		if (copy->elementTypeName == nullptr) {
			Memory_free(copy);
			return nullptr;
		}

		Memory_copy_array(copy->elementTypeName, source->elementTypeName, char, nameLength + 1);
	}

	if (copy->capacity > 0) {
		copy->elements = Memory_alloc_zero(value_T*, copy->capacity);

		if (copy->elements == nullptr) {
			Memory_free(copy->elementTypeName);
			Memory_free(copy);
			return nullptr;
		}
	}

	for (size_t i = 0; i < source->size; ++i) {
		copy->elements[i] = valueCopy(source->elements[i]);

		if (copy->elements[i] == nullptr) {
			arrayFree(copy);
			return nullptr;
		}
	}

	return copy;
}

// HELPERS

/*
 * Checks whether a value is compatible with an array's element type.
 */
static bool arrayElementMatchesType(const array_T* array, const value_T* value) {
    if (array == nullptr || value == nullptr) { return false; }

    // "auto" arrays accept any value type.
    if (array->elementType == VALUE_NULL) {
        return true;
    }
    
    // the runtime value must match the expected value category.
    if (array->elementType != value->type) {
		return false;
	}
	
	// generic construct arrays accept any construct type
	if (array->elementType == VALUE_CONSTRUCT) {
		if (String_compare(array->elementTypeName, "construct")) {
			return true;
		}
		
		// named construct arrays can only accept their own type
		if (value->constructValue.name == nullptr) {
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
    if (source == nullptr) {
        return nullptr;
    }

    if (capacity == 0) {
        capacity = 1;
    }
	
	array_T* result = Memory_new_zero(array_T);

    if (result == nullptr) {
        return nullptr;
    }
	
	result->elements = Memory_alloc_zero(value_T*, capacity);

    if (result->elements == nullptr) {
        Memory_free(result);
        return nullptr;
    }

    size_t typeNameLength = String_length(source->elementTypeName);
	
	result->elementTypeName = Memory_alloc_zero(char, typeNameLength + 1);

    if (result->elementTypeName == nullptr) {
        Memory_free(result->elements);
        Memory_free(result);
        return nullptr;
    }
	
	
    Memory_copy(result->elementTypeName, source->elementTypeName, typeNameLength + 1);

    result->elementType = source->elementType;
    result->capacity = capacity;
    result->size = 0;

    return result;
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
    if (!owned) {
        return (void*)0;
    }

    *owned = false;

    value_T* value;

    if (node && (node->type == AST_VARIABLE || node->type == AST_MEMBER_ACCESS)) {
        value = visitorGetAssignmentTargetValue(visitor, node);
    }
    else {
        value = visitorVisit(visitor, node);
        *owned = true;
    }

    if (!value) {
        return (void*)0;
    }

    if (!arrayGetData(value)) {
        visitorReportDiagnostic(
            visitor,
            node,
            "E2006",
            "Array operation requires a valid array argument."
        );

        if (*owned) {
            valueFree(value);
        }

        return (void*)0;
    }

    return value;
}

/*
 * Frees an array argument only when it is an owned temporary.
 */
static void arrayReleaseReadOnlyArgument(value_T* value, bool owned) {
    if (owned) {
        valueFree(value);
    }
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
        visitorReportDiagnostic(
            visitor,
            node,
            "E2041",
            "Array index must be an integer."
        );

        valueFree(value);
        return false;
    }

    if (value->intValue < 0) {
        visitorReportDiagnostic(
            visitor,
            node,
            "E2042",
            "Array index cannot be negative."
        );

        valueFree(value);
        return false;
    }

    *index = (size_t)value->intValue;

    valueFree(value);
    return true;
}

/*
 * Resolves the root variable of an array argument.
 * Recursively follows member access to find the owning binding.
 */
static variable_T* arrayGetRootVariable(ast_T* node) {
    if (!node) {
        return (void*)0;
    }

    if (node->type == AST_VARIABLE) {
        return scopeGetVariable(
            node->scope,
            node->variableName
        );
    }

    if (node->type == AST_MEMBER_ACCESS) {
        return arrayGetRootVariable(node->memberAccessObject);
    }

    return (void*)0;
}

/*
 * Resolves a mutable array argument to its actual stored value.
 * This avoids modifying the temporary copy returned by variable lookup.
 */
static value_T* arrayGetMutableArgument(visitor_T* visitor, ast_T* node) {
    if (!node || (node->type != AST_VARIABLE && node->type != AST_MEMBER_ACCESS)) {
		visitorReportDiagnostic(visitor, node, "E2043", "Array mutation requires an assignable array variable or field.");

        return (void*)0;
    }
    
    variable_T* rootVariable = arrayGetRootVariable(node);

    if (rootVariable && rootVariable->isReadOnly) {
		visitorReportDiagnostic(visitor, node, "E2050","Cannot modify an array through a constant variable.");

        return (void*)0;
    }

    value_T* value = visitorGetAssignmentTargetValue(visitor, node);

    if (!value) {
        return (void*)0;
    }

    if (!arrayGetData(value)) {
        visitorReportDiagnostic(visitor, node, "E2006", "Array operation requires a valid array argument.");

        return (void*)0;
    }

    return value;
}

/*
 * Multiplies an array's capacity by the specified growth factor.
 * Existing elements are preserved, and new slots are initialized to NULL.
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

	value_T** elements = realloc(
		array->elements,
		newCapacity * sizeof(value_T*)
	);

	if (!elements) {
		return false;
	}

	memset(
		elements + array->capacity,
		0,
		(newCapacity - array->capacity) * sizeof(value_T*)
	);

	array->elements = elements;
	array->capacity = newCapacity;

	return true;
}

// HELPERS END
		
static bool arrayValidateArgumentCount(visitor_T* visitor, ast_T** args, int argsSize, int expected) {
    if (argsSize == expected) {
        return true;
    }

    visitorReportDiagnostic(
        visitor,
        argsSize > 0 ? args[0] : NULL,
        "E2005",
        "Incorrect number of arguments for array operation."
    );

    return false;
}

value_T* builtinFunctionArraySize(visitor_T* visitor, ast_T** args, int argsSize) {
    if (!arrayValidateArgumentCount(visitor, args, argsSize, 1)) {
        return NULL;
    }

    bool argumentOwned;

    value_T* argument = arrayGetReadOnlyArgument(visitor, args[0], &argumentOwned);

    if (!argument) {
        return NULL;
    }

    size_t size = arrayGetData(argument)->size;
    arrayReleaseReadOnlyArgument(argument, argumentOwned);

    if (size > (size_t)INT64_MAX) {
        visitorReportDiagnostic(
            visitor,
            args[0],
            "E2007",
            "Array size exceeds supported integer range."
        );

        return NULL;
    }

    return valueInitInt((int64_t)size);
}

value_T* builtinFunctionArrayCapacity(visitor_T* visitor, ast_T** args, int argsSize) {
	if (!arrayValidateArgumentCount(visitor, args, argsSize, 1)) {
        return NULL;
    }

    bool argumentOwned;

    value_T* argument = arrayGetReadOnlyArgument(visitor, args[0], &argumentOwned);

    if (!argument) {
        return NULL;
    }

    size_t capacity = arrayGetData(argument)->capacity;

    arrayReleaseReadOnlyArgument(argument, argumentOwned);

    if (capacity > (size_t)INT64_MAX) {
        visitorReportDiagnostic(
            visitor,
            args[0],
            "E2007",
            "Array capacity exceeds supported integer range."
        );

        return NULL;
    }

    return valueInitInt((int64_t)capacity);
}

value_T* builtinFunctionArrayAdd(visitor_T* visitor, ast_T** args, int argsSize) {
    if (!arrayValidateArgumentCount(visitor, args, argsSize, 2)) {
        return NULL;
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
        visitorReportDiagnostic(
            visitor,
            args[0],
            "E2044",
            "Value type does not match the array element type."
        );

        valueFree(value);
        return nullptr;
    }

    if (array->size >= array->capacity) {
        visitorReportDiagnostic(
            visitor,
            args[0],
            "E2045",
            "Array capacity exceeded."
        );

        valueFree(value);
        return NULL;
    }

    value_T* copy = valueCopy(value);
    valueFree(value);

    if (!copy) {
        visitorReportDiagnostic(
            visitor,
            args[0],
            "E2004",
            "Failed to copy array element."
        );

        return NULL;
    }

    array->elements[array->size] = copy;
    array->size++;

    return valueInit(VALUE_NULL);
}

value_T* builtinFunctionArrayAt(visitor_T* visitor, ast_T** args, int argsSize) {
    if (!arrayValidateArgumentCount(visitor, args, argsSize, 2)) {
        return NULL;
    }

    bool argumentOwned;

    value_T* argument = arrayGetReadOnlyArgument(visitor, args[0], &argumentOwned);

    if (!argument) {
        return NULL;
    }

    array_T* array = arrayGetData(argument);

    size_t index;

    if (!arrayEvaluateIndex(visitor, args[1], &index)) {
        arrayReleaseReadOnlyArgument(argument, argumentOwned);
        return NULL;
    }

    if (index >= array->size) {
        visitorReportDiagnostic(
            visitor,
            args[0],
            "E2046",
            "Array index is out of bounds."
        );

        arrayReleaseReadOnlyArgument(argument, argumentOwned);
        return NULL;
    }

    value_T* result = valueCopy(array->elements[index]);

    arrayReleaseReadOnlyArgument(argument, argumentOwned);

    if (!result) {
        visitorReportDiagnostic(
            visitor,
            args[0],
            "E2004",
            "Failed to copy array element."
        );
    }

    return result;
}

value_T* builtinFunctionArrayCarve(visitor_T* visitor, ast_T** args, int argsSize) {
    if (!arrayValidateArgumentCount(visitor, args, argsSize, 3)) {
        return NULL;
    }

    bool argumentOwned;

    value_T* argument = arrayGetReadOnlyArgument(
        visitor,
        args[0],
        &argumentOwned
    );

    if (!argument) {
        return NULL;
    }

    array_T* array = arrayGetData(argument);

    size_t start;
    size_t end;

    if (!arrayEvaluateIndex(visitor, args[1], &start)) {
        arrayReleaseReadOnlyArgument(argument, argumentOwned);
        return NULL;
    }

    if (!arrayEvaluateIndex(visitor, args[2], &end)) {
        arrayReleaseReadOnlyArgument(argument, argumentOwned);
        return NULL;
    }

    if (start > end || end > array->size) {
        visitorReportDiagnostic(
            visitor,
            args[0],
            "E2047",
            "Invalid array range for carve."
        );

        arrayReleaseReadOnlyArgument(argument, argumentOwned);
        return NULL;
    }

    size_t count = end - start;

    array_T* carved = arrayCreateLike(array, count);

    if (!carved) {
        visitorReportDiagnostic(
            visitor,
            args[0],
            "E2004",
            "Failed to allocate carved array."
        );

        arrayReleaseReadOnlyArgument(argument, argumentOwned);
        return NULL;
    }

    for (size_t i = 0; i < count; i++) {
        carved->elements[i] = valueCopy(array->elements[start + i]);

        if (!carved->elements[i]) {
            arrayFree(carved);

            visitorReportDiagnostic(
                visitor,
                args[0],
                "E2004",
                "Failed to copy an element while carving an array."
            );

            arrayReleaseReadOnlyArgument(argument, argumentOwned);
            return NULL;
        }

        carved->size++;
    }

	value_T* result = valueInitNative(moduleGetNativeType(moduleRegistryGet(visitor->modules, "std:array"), "array"), carved);

	if (!result) {
		arrayFree(carved);
		arrayReleaseReadOnlyArgument(argument, argumentOwned);
		return nullptr;
	}
	
	arrayFree(carved);
}

value_T* builtinFunctionArrayMend(visitor_T* visitor, ast_T** args, int argsSize) {
    if (!arrayValidateArgumentCount(visitor, args, argsSize, 4)) {
        return NULL;
    }

    value_T* destinationValue = arrayGetMutableArgument(
        visitor,
        args[0]
    );

    if (!destinationValue) {
        return NULL;
    }

    array_T* destination = arrayGetData(destinationValue);

    bool sourceOwned;

    value_T* sourceValue = arrayGetReadOnlyArgument(
        visitor,
        args[1],
        &sourceOwned
    );

    if (!sourceValue) {
        return NULL;
    }

    array_T* source = arrayGetData(sourceValue);

    size_t start;
    size_t end;

    if (!arrayEvaluateIndex(visitor, args[2], &start)) {
        arrayReleaseReadOnlyArgument(sourceValue, sourceOwned);
        return NULL;
    }

    if (!arrayEvaluateIndex(visitor, args[3], &end)) {
        arrayReleaseReadOnlyArgument(sourceValue, sourceOwned);
        return NULL;
    }

    if (start > end || end > source->size) {
        visitorReportDiagnostic(
            visitor,
            args[0],
            "E2047",
            "Invalid array range for mend."
        );

        arrayReleaseReadOnlyArgument(sourceValue, sourceOwned);
        return NULL;
    }

    size_t count = end - start;

    if (count > destination->capacity - destination->size) {
        visitorReportDiagnostic(
            visitor,
            args[0],
            "E2045",
            "Array capacity exceeded."
        );

        arrayReleaseReadOnlyArgument(sourceValue, sourceOwned);
        return NULL;
    }

    for (size_t i = start; i < end; i++) {
        if (!arrayElementMatchesType(destination, source->elements[i])) {
            visitorReportDiagnostic(
                visitor,
                args[0],
                "E2044",
                "Source element type does not match the destination array type."
            );

            arrayReleaseReadOnlyArgument(sourceValue, sourceOwned);
            return NULL;
        }
    }

    /*
     * Copy into temporary storage first.
     * This also makes mend(array, array, start, end) safe.
     */
    value_T** copies = calloc(
        count ? count : 1,
        sizeof(value_T*)
    );

    if (!copies) {
        visitorReportDiagnostic(
            visitor,
            args[0],
            "E2004",
            "Failed to allocate array elements."
        );

        arrayReleaseReadOnlyArgument(sourceValue, sourceOwned);
        return NULL;
    }

    for (size_t i = 0; i < count; i++) {
        copies[i] = valueCopy(source->elements[start + i]);

        if (!copies[i]) {
            for (size_t j = 0; j < i; j++) {
                valueFree(copies[j]);
            }

            free(copies);

            visitorReportDiagnostic(
                visitor,
                args[0],
                "E2004",
                "Failed to copy elements while appending an array range."
            );

            arrayReleaseReadOnlyArgument(sourceValue, sourceOwned);
            return NULL;
        }
    }

    for (size_t i = 0; i < count; i++) {
        destination->elements[destination->size + i] = copies[i];
    }

    destination->size += count;

    free(copies);

    arrayReleaseReadOnlyArgument(sourceValue, sourceOwned);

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
        visitorReportDiagnostic(
            visitor,
            args[0],
            "E2046",
            "Array index is out of bounds."
        );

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
        return NULL;
    }

    value_T* argument = arrayGetMutableArgument(visitor, args[0]);

    if (!argument) {
        return NULL;
    }

    array_T* array = arrayGetData(argument);

    value_T* factorValue = visitorVisit(visitor, args[1]);

    if (!factorValue) {
        return NULL;
    }

    if (factorValue->type != VALUE_INT || factorValue->intValue < 2) {
        visitorReportDiagnostic(
            visitor,
            args[0],
            "E2048",
            "Array growth factor must be an integer greater than or equal to two."
        );

        valueFree(factorValue);
        return NULL;
    }

    size_t factor = (size_t)factorValue->intValue;

    valueFree(factorValue);

    if (!arrayGrowCapacity(array, factor)) {
        visitorReportDiagnostic(
            visitor,
            args[0],
            "E2004",
            "Failed to grow array or requested capacity is too large."
        );

        return NULL;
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

	if (arrayType == nullptr) {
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
