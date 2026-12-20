#ifndef BUILTIN_REGISTRY_H
#define BUILTIN_REGISTRY_H

#include "scope.h"
#include "module.h"

void builtinRegisterCore(module_T* module);
void builtinRegisterArray(module_T* module);
void builtinRegisterString(module_T* module);
void builtinRegisterRaylib(module_T* module);
void builtinRegisterUtils(module_T* module);
void builtinRegisterModules(moduleRegistry_T* modules);

#endif
