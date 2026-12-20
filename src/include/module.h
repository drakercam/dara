#ifndef MODULE_H
#define MODULE_H

#include "scope.h"
#include "native_type.h"

typedef struct MODULE_STRUCT module_T;
typedef void (*moduleLoadFunc)(module_T* module);
typedef struct AST_STRUCT ast_T;
typedef struct MODULE_REGISTRY_STRUCT moduleRegistry_T;

typedef enum MODULE_STATE {
	MODULE_UNLOADED,
	MODULE_LOADING,
	MODULE_LOADED,
	MODULE_FAILED
	
} moduleState_T;

typedef enum MODULE_TYPE {
	MODULE_NATIVE,
	MODULE_DARA
	
} moduleType_T;

struct MODULE_STRUCT {
	char* name;
	char* path;
	scope_T* scope;
	
	nativeType_T** types;
	size_t typesSize;
	nativeType_T* defaultType;
	
	moduleState_T state;
	moduleType_T type;
	moduleLoadFunc load;
	
	// for the loader
	moduleRegistry_T* registry;
	ast_T* ast;
};

struct MODULE_REGISTRY_STRUCT {
	module_T** modules;
	size_t modulesSize;
};

moduleRegistry_T* moduleRegistryInit(void);
void moduleRegistryFree(moduleRegistry_T* registry);

module_T* moduleRegistryGet(moduleRegistry_T* registry, const char* name);
bool moduleRegistryImport(moduleRegistry_T* registry, const char* name);
module_T* moduleRegistryAdd(moduleRegistry_T* registry, const char* name, moduleType_T type, moduleLoadFunc load);

callable_T* moduleRegistryGetCallable(moduleRegistry_T* registry, scope_T* fallbackScope, const char* qualifiedName);
ast_T* moduleRegistryGetConstructDefinition(moduleRegistry_T* registry, scope_T* fallbackScope, const char* qualifiedName);

nativeType_T* moduleRegisterNativeType(module_T* module, const char* name, size_t size);
nativeType_T* moduleGetNativeType(module_T* module, const char* name);
nativeType_T* moduleRegistryGetNativeType(moduleRegistry_T* registry, const char* qualifiedName);

#endif
