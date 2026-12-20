#ifndef MEMORY_HANDLING_H
#define MEMORY_HANDLING_H

#include <stdlib.h>
#include <stddef.h>
#include <string.h>

// allocate one object
#define Memory_new(type) \
	((type*)malloc(sizeof(type)))

// allocate one zero-initialized object
#define Memory_new_zero(type) \
	((type*)calloc(1, sizeof(type)))

// allocate an array of objects
#define Memory_alloc(type, count) \
	((type*)malloc(sizeof(type) * count))

// allocate a zero-initialized array of objects
#define Memory_alloc_zero(type, count) \
	((type*)calloc(count, sizeof(type)))

// resize an existing allocation
#define Memory_realloc(ptr, count) \
	(typeof(ptr))realloc((ptr), sizeof(*(ptr)) * (count))

// copy a block of memory from src to dest of type
#define Memory_copy(dest, src, size) \
	memcpy((dest), (src), (size))

// copy an array of memory from src to dest of type and count
#define Memory_copy_array(dest, src, type, count) \
	memcpy((dest), (src), sizeof(type) * (count))
	
// set a block of memory to a byte value
#define Memory_set(ptr, value, size) \
	memset((ptr), (value), (size))

// free an allocation and nullify the pointer
#define Memory_free(ptr) \
	do { \
		free(ptr); \
		(ptr) = nullptr; \
	} while(0)

#endif
