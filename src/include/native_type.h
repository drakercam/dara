#ifndef NATIVE_TYPE_H
#define NATIVE_TYPE_H

#include <stddef.h>

struct VISITOR_STRUCT;
struct AST_STRUCT;
struct VALUE_STRUCT;

typedef void* (*nativeTypeCopyFunc)(const void* data);
typedef void (*nativeTypeDestroyFunc)(void* data);

typedef value_T* (*nativeTypeGetFieldFunc)(const void* data, const char* name);
typedef bool (*nativeTypeSetFieldFunc)(void* data, const char* name, const value_T* value);

typedef struct VALUE_STRUCT* (*nativeTypeConstructFunc)(
	struct VISITOR_STRUCT* visitor,
	const struct AST_STRUCT* node
);

typedef struct NATIVE_TYPE_STRUCT {
	char* name;
	size_t size;

	nativeTypeCopyFunc copy;
	nativeTypeDestroyFunc destroy;
	
	nativeTypeGetFieldFunc getField;
	nativeTypeSetFieldFunc setField;
	
	nativeTypeConstructFunc construct;

} nativeType_T;

#endif
