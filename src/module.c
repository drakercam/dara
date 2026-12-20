#include "include/module.h"
#include "include/ast.h"
#include "include/lexer.h"
#include "include/parser.h"

#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>

#include "ctools/memory_handling.h"
#include "ctools/string_handling.h"
#include "ctools/error_handling.h"
#include "ctools/file_handling.h"

static void daraModuleLoad(module_T* module);

moduleRegistry_T* moduleRegistryInit(void) {
	moduleRegistry_T* registry = Memory_new_zero(moduleRegistry_T);
	IF_NULLPTR_RETURN_RESULT(registry, "Failed to allocate module registry.", nullptr);
	return registry;
}

static void daraModuleLoad(module_T* module) {
	IF_NULLPTR_RETURN(module, "Dara module is nullptr");
	const char* path = module->path;
	
	if (path == nullptr) {
		LOG_ERROR("Dara module path is nullptr");
		module->state = MODULE_FAILED;
		return;
	}

	File file;
	File_zero_set(&file);
	File_set_name(&file, path);
	File_read_contents(&file);

	if (file.contents == nullptr) {
		ERROR_FORMAT("Failed to read Dara module '%s'.", path);
		module->state = MODULE_FAILED;
		return;
	}

	lexer_T* lexer = lexerInit(file.contents, path);

	if (lexer == nullptr) {
		module->state = MODULE_FAILED;
		File_free(&file);
		return;
	}

	parser_T* parser = parserInit(lexer, module->registry);

	if (parser == nullptr) {
		module->state = MODULE_FAILED;
		lexerFree(lexer);
		return;
	}

	parser->fileName = path;

	module->ast = parserParse(parser, parser->scope);

	if (module->ast == nullptr) {
		module->state = MODULE_FAILED;
	} else {
		scopeFree(module->scope);
		module->scope = parser->scope;
		parser->scope = nullptr;
	}

	parserFree(parser);
	lexerFree(lexer);
}

static void nativeTypeFree(nativeType_T* type) {
	if (type == nullptr) {
		return;
	}

	Memory_free(type->name);
	Memory_free(type);
}

static void moduleFree(module_T* module) {
	if (module == nullptr) {
		return;
	}
	
	Memory_free(module->name);
	Memory_free(module->path);
	scopeFree(module->scope);
	astFree(module->ast);
	
	for (size_t i = 0; i < module->typesSize; ++i) {
		nativeTypeFree(module->types[i]);
	}
	
	Memory_free(module->types);
	Memory_free(module);
}

void moduleRegistryFree(moduleRegistry_T* registry) {
	if (registry == nullptr) {
		return;
	}
	
	for (size_t i = 0; i < registry->modulesSize; ++i) {
		moduleFree(registry->modules[i]);
	}
	
	Memory_free(registry->modules);
	Memory_free(registry);
}

module_T* moduleRegistryGet(moduleRegistry_T* registry, const char* name) {
	IF_NULLPTR_RETURN_RESULT(registry, "Provided Module registry in get() is nullptr.", nullptr);
	IF_NULLPTR_RETURN_RESULT(name, "Provided name to search in Module registry is nullptr", nullptr);
	
	for (size_t i = 0; i < registry->modulesSize; ++i) {
		module_T* module = registry->modules[i];
		if (String_compare(module->name, name)) {
			return module;
		}
	}
	
	return nullptr;
}

bool moduleRegistryImport(moduleRegistry_T* registry, const char* name) {
	IF_NULLPTR_RETURN_RESULT(registry, "Module registry is nullptr.", false);
	IF_NULLPTR_RETURN_RESULT(name, "Module name is nullptr.", false);

	module_T* module = moduleRegistryGet(registry, name);

	if (module == nullptr) {
		const char* baseName = String_basename(name);
		const char* extension = ".dara";

		bool hasExtension = String_ends_with(baseName, extension);

		size_t logicalLength = String_length_without_suffix(baseName, extension);

		IF_ERROR_RETURN_RESULT(logicalLength == 0, "Dara module name is empty.", false);

		char* logicalName = Memory_alloc_zero(char, logicalLength + 1);
		if (logicalName == nullptr) {
			LOG_ERROR("Failed to allocate logical module name.");
			return false;
		}
		
		String_copy_n(logicalName, baseName, logicalLength);

		// Check for an existing module with the same logical name.
		module = moduleRegistryGet(registry, logicalName);

		if (module != nullptr) {
			ERROR_FORMAT("Module name '%s' is already registered.", logicalName);
			Memory_free(logicalName);
			return false;
		}

		module = moduleRegistryAdd(registry, logicalName, MODULE_DARA, daraModuleLoad);
		Memory_free(logicalName);

		if (module == nullptr) {
			ERROR_FORMAT("Failed to register Dara module '%s'.", name);
			return false;
		}

		size_t pathLength = String_length(name) + (hasExtension ? 0 : String_length(extension));
		module->path = Memory_alloc_zero(char, pathLength + 1);

		if (module->path == nullptr) {
			LOG_ERROR("Failed to allocate Dara module path.");
			module->state = MODULE_FAILED;
			return false;
		}

		String_copy(module->path, name);

		if (!hasExtension) {
			String_cat(module->path, extension);
		}
	}

	if (module->state == MODULE_LOADED) {
		return true;
	}

	if (module->state == MODULE_LOADING) {
		ERROR_FORMAT("Circular module import detected for '%s'.", name);
		return false;
	}

	if (module->state == MODULE_FAILED) {
		ERROR_FORMAT("Module '%s' previously failed to load.", name);
		return false;
	}

	if (module->load == nullptr) {
		ERROR_FORMAT("Module '%s' has no loader.", name);
		module->state = MODULE_FAILED;
		return false;
	}

	module->state = MODULE_LOADING;
	module->load(module);

	if (module->state == MODULE_FAILED) {
		return false;
	}

	module->state = MODULE_LOADED;

	return true;
}

nativeType_T* moduleGetNativeType(module_T* module, const char* name) {
	IF_NULLPTR_RETURN_RESULT(module, "Module is nullptr", nullptr);
	IF_NULLPTR_RETURN_RESULT(name, "Native type name is nullptr", nullptr);
	
	for (size_t i = 0; i < module->typesSize; ++i) {
		nativeType_T* type = module->types[i];
		if (String_compare(type->name, name)) {
			return type;
		}
	}
	
	return nullptr;
}

static void getMatchingModuleLength(moduleRegistry_T* registry, const char* qualifiedName, module_T** matchingModule, size_t* matchingLength) {
	for (size_t i = 0; i < registry->modulesSize; ++i) {
		module_T* module = registry->modules[i];
		size_t moduleLength = String_length(module->name);
		
		if (moduleLength <= *matchingLength) {
			continue;
		}
		
		if (!String_compare_n(qualifiedName, module->name, moduleLength)) {
			continue;
		}
		
		char separator = qualifiedName[moduleLength];
		if (!Char_is_char(separator, '.') && !Char_is_char(separator, ':')) {
			continue;
		}
		
		if (Char_is_char(qualifiedName[moduleLength + 1], '\0')) {
			continue;
		}
		
		*matchingModule = module;
		*matchingLength = moduleLength;
	}
}

nativeType_T* moduleRegistryGetNativeType(moduleRegistry_T* registry, const char* qualifiedName) {
	if (registry == nullptr || qualifiedName == nullptr) {
		return nullptr;
	}

	// Check whether the name directly identifies a module.
	module_T* module = moduleRegistryGet(registry, qualifiedName);

	if (module != nullptr) {
		return module->defaultType;
	}

	// Resolve qualified native types.
	module_T* matchingModule = nullptr;
	size_t matchingLength = 0;

	getMatchingModuleLength(registry, qualifiedName, &matchingModule, &matchingLength);

	if (matchingModule != nullptr) {
		const char* typeName = qualifiedName + matchingLength + 1;
		return moduleGetNativeType(matchingModule, typeName);
	}

	// Resolve unqualified native types across registered modules.
	nativeType_T* matchingType = nullptr;

	for (size_t i = 0; i < registry->modulesSize; ++i) {
		nativeType_T* type = moduleGetNativeType(registry->modules[i], qualifiedName);

		if (type == nullptr) {
			continue;
		}

		// Ambiguous native type names are not resolved.
		if (matchingType != nullptr) {
			return nullptr;
		}

		matchingType = type;
	}

	return matchingType;
}

nativeType_T* moduleRegisterNativeType(module_T* module, const char* name, size_t size) {
	IF_NULLPTR_RETURN_RESULT(module, "Module is nullptr", nullptr);
	IF_NULLPTR_RETURN_RESULT(name, "Native type name is nullptr", nullptr);
	
	IF_ERROR_RETURN_RESULT(Char_is_char(name[0], '\0'), "Native type name is empty", nullptr);
	IF_ERROR_RETURN_RESULT(size == 0, "Native type size cannot be zero", nullptr);
	IF_ERROR_RETURN_RESULT(moduleGetNativeType(module, name) != nullptr, "Duplicate native types are not allowed", nullptr);
	
	nativeType_T* type = Memory_new_zero(nativeType_T);
	IF_NULLPTR_RETURN_RESULT(type, "Failed to allocate native type", nullptr);
	
	type->name = Memory_alloc_zero(char, String_length(name) + 1);
	if (type->name == nullptr) {
		LOG_ERROR("Failed to allocate native type name");
		Memory_free(type);
		return nullptr;
	}
	
	String_copy(type->name, name);
	type->size = size;
	nativeType_T** types = Memory_realloc(module->types, module->typesSize + 1);
	if (types == nullptr) {
		LOG_ERROR("Failed to allocate native types array for module");
		Memory_free(type->name);
		Memory_free(type);
		return nullptr;
	}
	
	module->types = types;
	module->types[module->typesSize] = type;
	module->typesSize++;
	
	if (module->defaultType == nullptr) {
		module->defaultType = type;
	}
	
	return type;
}

module_T* moduleRegistryAdd(moduleRegistry_T* registry, const char* name, moduleType_T type, moduleLoadFunc load) {
	IF_NULLPTR_RETURN_RESULT(registry, "Provided Module registry in add() is nullptr.", nullptr);
	IF_NULLPTR_RETURN_RESULT(name, "Provided name to check for duplicates in module registry is nullptr.", nullptr);
	
	IF_ERROR_RETURN_RESULT(Char_is_char(name[0], '\0'), "The module name is empty.", nullptr);
	IF_ERROR_RETURN_RESULT(moduleRegistryGet(registry, name) != nullptr, "Duplicate modules not allowed in registry", nullptr);
	
	module_T* module = Memory_new_zero(module_T);
	IF_NULLPTR_RETURN_RESULT(module, "Failed to allocate module", nullptr);
	
	module->name = Memory_alloc_zero(char, String_length(name) + 1);
	
	if (module->name == nullptr) {
		LOG_ERROR("Failed to allocate module->name");
		Memory_free(module);
		return nullptr;
	}
	
	String_copy(module->name, name);
	
	module->scope = scopeInit();
	module->registry = registry;
	
	if (module->scope == nullptr) {
		LOG_ERROR("Failed to initialize module scope");
		Memory_free(module->name);
		Memory_free(module);
		return nullptr;
	}
	
	module->type = type;
	module->state = MODULE_UNLOADED;
	module->load = load;
	module_T** modules = Memory_realloc(registry->modules, registry->modulesSize + 1);
	
	if (modules == nullptr) {
		LOG_ERROR("Failed to allocate modules");
		moduleFree(module);
		return nullptr;
	}
	
	registry->modules = modules;
	registry->modules[registry->modulesSize] = module;
	registry->modulesSize++;

	return module;
}

callable_T* moduleRegistryGetCallable(moduleRegistry_T* registry, scope_T* fallbackScope, const char* qualifiedName) {
	IF_NULLPTR_RETURN_RESULT(qualifiedName, "Callable name is nullptr", nullptr);
	if (registry == nullptr) {
		return scopeGetCallable(fallbackScope, qualifiedName);
	}
	
	module_T* matchingModule = nullptr;
	size_t matchingLength = 0;
	
	getMatchingModuleLength(registry, qualifiedName, &matchingModule, &matchingLength);
	
	if (matchingModule != nullptr) {
		const char* callableName = qualifiedName + matchingLength + 1;
		return scopeGetCallable(matchingModule->scope, callableName);
	}
	
	return scopeGetCallable(fallbackScope, qualifiedName);
}

ast_T* moduleRegistryGetConstructDefinition(moduleRegistry_T* registry, scope_T* fallbackScope, const char* qualifiedName) {
	IF_NULLPTR_RETURN_RESULT(qualifiedName, "Construct name is nullptr.", nullptr);
	
	if (registry == nullptr) {
		return scopeGetQualifiedConstructDefinition(fallbackScope, qualifiedName);
	}
	
	module_T* matchingModule = nullptr;
	size_t matchingLength = 0;
	
	getMatchingModuleLength(registry, qualifiedName, &matchingModule, &matchingLength);
	
	if (matchingModule != nullptr) {
		const char* constructName = qualifiedName + matchingLength + 1;
		return scopeGetQualifiedConstructDefinition(matchingModule->scope, constructName);
	}
	
	return scopeGetQualifiedConstructDefinition(fallbackScope, qualifiedName);
}
