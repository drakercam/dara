#include "../include/builtin_registry.h"
#include "../include/builtin_functions.h"

void builtinRegisterModules(moduleRegistry_T* modules) {
	moduleRegistryAdd(modules, "std:array", MODULE_NATIVE, builtinRegisterArray);
	moduleRegistryAdd(modules, "std:string", MODULE_NATIVE, builtinRegisterString);
	moduleRegistryAdd(modules, "rl", MODULE_NATIVE, builtinRegisterRaylib);
	moduleRegistryAdd(modules, "std:core", MODULE_NATIVE, builtinRegisterCore);
	moduleRegistryAdd(modules, "std:timer", MODULE_NATIVE, builtinRegisterUtils);
}
