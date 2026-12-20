#ifndef ARRAY_H
#define ARRAY_H

#include <stddef.h>

#include "value.h"

typedef struct ARRAY_STRUCT {
	value_T** elements;
	size_t size;
	size_t capacity;

	int elementType;
	char* elementTypeName;

} array_T;

void arrayFree(array_T* array);

#endif
