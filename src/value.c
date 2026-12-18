#include "include/value.h"
#include "include/builtin_functions.h"
#include "include/profiler.h"
#include "include/native_type.h"

#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>

#include "ctools/memory_handling.h"
#include "ctools/error_handling.h"
#include "ctools/string_handling.h"

value_T* valueInit(int type) {
	value_T* value = Memory_new_zero(value_T);
	
	IF_NULLPTR_EXIT(value, "Failed to allocate value.", EXIT_FAILURE);
	
	PROFILE_VALUE_ALLOC(sizeof(value_T));
	
	value->type = type;
	
	return value;
}

static void valueFreeContents(value_T* value) {
    switch (value->type) {
        case VALUE_NULL:
        case VALUE_INT:
        case VALUE_FLOAT:
        case VALUE_BOOLEAN:
            break;

        case VALUE_STRING:
			Memory_free(value->stringValue);
            break;

        case VALUE_CONSTRUCT:
			Memory_free(value->constructValue.name);

            for (size_t i = 0;
                 i < value->constructValue.fieldsSize;
                 ++i) {
                valueField_T* field =
                    &value->constructValue.fields[i];
				
				Memory_free(field->name);
                valueFree(field->value);
            }
			
			Memory_free(value->constructValue.fields);
            break;
            
        case VALUE_NATIVE:
			if (value->nativeValue.type->destroy != nullptr) {
				value->nativeValue.type->destroy(value->nativeValue.data);
			} else {
				Memory_free(value->nativeValue.data);
			}
			break;
    }
}

void valueFree(value_T* value) {    
    if (value == nullptr) 
		return;
    valueFreeContents(value);
    PROFILE_VALUE_FREE();
    Memory_free(value);
}

void valueReplace(value_T* destination, value_T* source) {    
	IF_ERROR_RETURN(destination == source, "Destination and source are the same.");
	IF_NULLPTR_RETURN(source, "Source is nullptr.");
	IF_NULLPTR_RETURN(destination, "Destination is nullptr.");

    // Release the destination's old contents, not its allocation.
	valueFreeContents(destination);

    // Transfer the source's contents into the existing destination.
    Memory_copy(destination, source, sizeof(value_T));
    
    PROFILE_VALUE_FREE();

    // The destination now owns the transferred contents.
    // Free only the source's outer allocation.
    Memory_free(source);
}

value_T* valueInitInt(int64_t number) {
	value_T* value = valueInit(VALUE_INT);
	
	value->intValue = number;
	
	return value;
}

value_T* valueInitFloat(double number) {
	value_T* value = valueInit(VALUE_FLOAT);
	
	value->floatValue = number;
	
	return value;
}

value_T* valueInitString(const char* string) {
	value_T* value = valueInit(VALUE_STRING);
	
	value->stringValue = Memory_alloc(char, String_length(string) + 1);
	String_copy(value->stringValue, string);
	
	return value;
}

value_T* valueInitBoolean(bool boolean) {
	value_T* value = valueInit(VALUE_BOOLEAN);
	
	value->booleanValue = boolean;
	
	return value;
}

value_T* valueInitConstruct(const char* name) {
    value_T* value = valueInit(VALUE_CONSTRUCT);

    value->constructValue.name = Memory_alloc(char, String_length(name) + 1);
    String_copy(value->constructValue.name, name);

    value->constructValue.fields = nullptr;
    value->constructValue.fieldsSize = 0;

    return value;
}

value_T* valueInitNative(const nativeType_T* type, const void* data) {
	IF_NULLPTR_RETURN_RESULT(type, "Native type is nullptr.", nullptr);

	value_T* value = valueInit(VALUE_NULL);

	void* nativeData = nullptr;

	if (data != nullptr && type->copy != nullptr) {
		nativeData = type->copy(data);
	} else {
		nativeData = Memory_alloc_zero(char, type->size);

		if (nativeData != nullptr && data != nullptr) {
			Memory_copy(nativeData, data, type->size);
		}
	}

	if (nativeData == nullptr) {
		LOG_ERROR("Failed to allocate native value data");
		valueFree(value);
		return nullptr;
	}

	value->type = VALUE_NATIVE;
	value->nativeValue.type = type;
	value->nativeValue.data = nativeData;

	return value;
}

value_T* valueConstructSetField(value_T* value, const char* name, value_T* fieldValue) {
	IF_ERROR_RETURN_RESULT(value->type != VALUE_CONSTRUCT, "Value is not a construct.", nullptr);
	
	for (size_t i = 0; i < value->constructValue.fieldsSize; ++i) {
		valueField_T* field = &value->constructValue.fields[i];
		if (String_compare(field->name, name)) {
			valueFree(field->value);
			field->value = fieldValue;
			return fieldValue;
		}
	}
	
	size_t fieldIndex = value->constructValue.fieldsSize;
		
	valueField_T* fields = Memory_realloc(value->constructValue.fields, fieldIndex + 1);

	IF_NULLPTR_RETURN_RESULT(fields, "Failed to allocate construct field.", nullptr);

	value->constructValue.fields = fields;
	
	valueField_T* field = &value->constructValue.fields[fieldIndex];
	
	field->name = Memory_alloc(char, String_length(name) + 1);
	String_copy(field->name, name);
		
	field->value = fieldValue;
	value->constructValue.fieldsSize += 1;
	
	return fieldValue;
}

value_T* valueConstructGetField(value_T* value, const char* name) {
	IF_ERROR_RETURN_RESULT(value->type != VALUE_CONSTRUCT, "The value is not a construct.", nullptr);
	
	for (size_t i = 0; i < value->constructValue.fieldsSize; ++i) {
		valueField_T* field = &value->constructValue.fields[i];
		
		if (String_compare(field->name, name)) {
			return field->value;
		}
	}
	
	return nullptr;
}

value_T* valueCopy(const value_T* value) {
	IF_NULLPTR_RETURN_RESULT(value, "Cannot copy nullptr value.", nullptr);
	
	switch (value->type) {
		case VALUE_NULL:
			return valueInit(VALUE_NULL);

		case VALUE_INT:
			return valueInitInt(value->intValue);

		case VALUE_FLOAT:
			return valueInitFloat(value->floatValue);
			
		case VALUE_BOOLEAN:
			return valueInitBoolean(value->booleanValue);

		case VALUE_STRING:
			return valueInitString(value->stringValue);
			
		case VALUE_NATIVE:
			return valueInitNative(value->nativeValue.type, value->nativeValue.data);

		case VALUE_CONSTRUCT: {
			value_T* copy = valueInitConstruct(value->constructValue.name);

			for (size_t i = 0; i < value->constructValue.fieldsSize; ++i) {
				valueField_T* field = &value->constructValue.fields[i];

				valueConstructSetField(copy, field->name, valueCopy(field->value));
			}

			return copy;
		}
	}
	
	return nullptr;
}
