#ifndef NATIVE_TYPE_H
#define NATIVE_TYPE_H

#include <stddef.h>

struct VISITOR_STRUCT;
struct AST_STRUCT;
struct VALUE_STRUCT;

typedef void* (*nativeTypeCopyFunc)(const void* data);
typedef void (*nativeTypeDestroyFunc)(void* data);

typedef struct VALUE_STRUCT* (*nativeTypeConstructFunc)(
	struct VISITOR_STRUCT* visitor,
	const struct AST_STRUCT* node
);

typedef struct NATIVE_TYPE_STRUCT {
	char* name;
	size_t size;

	nativeTypeCopyFunc copy;
	nativeTypeDestroyFunc destroy;
	nativeTypeConstructFunc construct;

} nativeType_T;

#endif
