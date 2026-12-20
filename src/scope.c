#include "include/scope.h"
#include "include/ast.h"
#include "include/profiler.h"

#include <stdlib.h>
#include <stddef.h>

#include "ctools/error_handling.h"
#include "ctools/memory_handling.h"
#include "ctools/string_handling.h"

scope_T* scopeInit() {
	scope_T* scope = Memory_new_zero(scope_T);
    
    IF_NULLPTR_RETURN_RESULT(scope, "Failed to allocate scope.", nullptr);
	
	scope->callables = nullptr;
	scope->callablesSize = 0;
	
	scope->variables = nullptr;
	scope->variablesSize = 0;
	
	scope->constructDefinitions = nullptr;
	scope->constructDefinitionsSize = 0;
	
	scope->namespaceDefinitions = nullptr;
	scope->namespaceDefinitionsSize = 0;
	
	return scope;
}

scope_T* scopeInitChild(scope_T* parent) {    
    IF_NULLPTR_RETURN_RESULT(parent, "Parent is nullptr", nullptr);
	
	scope_T* scope = scopeInit();
	
	IF_NULLPTR_RETURN_RESULT(scope, "Failed to initialize child scope", nullptr);
	
    scope->parent = parent;

    return scope;
}

void scopeFree(scope_T* scope) {
	if (scope == nullptr) return;
	
	Memory_free(scope->constructDefinitions);
	Memory_free(scope->namespaceDefinitions);
	
	for (size_t i = 0; i < scope->variablesSize; ++i) {
		variable_T* variable = scope->variables[i];
		
		Memory_free(variable->name);
		if (variable->ownsValue) {
			valueFree(variable->value);
		}
		Memory_free(variable);
	}
	
	for (size_t i = 0; i < scope->callablesSize; ++i) {
		callable_T* callable = scope->callables[i];
		
		Memory_free(callable->name);
		Memory_free(callable);
	}
	
	Memory_free(scope->callables);
	Memory_free(scope->variables);
	Memory_free(scope);
}

/*
 * Checks whether a callable with the given name already exists
 * in the supplied scope.
 */
static callable_T* scopeFindLocalCallable(scope_T* scope, const char* qualifiedName) {
	for (size_t i = 0; i < scope->callablesSize; ++i) {
		callable_T* callable = scope->callables[i];

		if (String_compare(callable->name, qualifiedName)) { return callable; }
	}

	return nullptr;
}

/*
 * Registers a callable in the supplied scope.
 *
 * The registry takes ownership of the callable record and its name,
 * but never takes ownership of the implementation itself.
 */
static callable_T* scopeRegisterCallable(scope_T* scope, const char* qualifiedName,callableType_T type) {
    IF_NULLPTR_RETURN_RESULT(scope, "The supplied scope to register in is nullptr.", nullptr);
    IF_NULLPTR_RETURN_RESULT(qualifiedName, "The qualified name provided is nullptr.", nullptr);
	if (qualifiedName[0] == '\0') return nullptr;
	
    if (scopeFindLocalCallable(scope, qualifiedName) != nullptr) {
        return nullptr;
    }

    callable_T* callable = Memory_new_zero(callable_T);
    
    IF_NULLPTR_RETURN_RESULT(callable, "Failed to allocate callable", nullptr);

    callable->name = Memory_alloc(char, String_length(qualifiedName) + 1);

    if (callable->name == nullptr) {
        Memory_free(callable);
        return nullptr;
    }
	
	String_copy(callable->name, qualifiedName);
    callable->type = type;
	
	callable_T** callables = Memory_realloc(scope->callables, scope->callablesSize + 1);

    if (callables == nullptr) {
        Memory_free(callable->name);
        Memory_free(callable);
        return nullptr;
    }

    scope->callables = callables;
    scope->callables[scope->callablesSize] = callable;
    scope->callablesSize++;

    return callable;
}

/*
 * Registers a native C function.
 */
callable_T* scopeRegisterNativeFunction(scope_T* scope, const char* qualifiedName, nativeFunction_T callback) {    
    IF_NULLPTR_RETURN_RESULT(callback, "Native callback function is nullptr.", nullptr);

    callable_T* callable = scopeRegisterCallable(scope, qualifiedName, CALLABLE_NATIVE);

    IF_NULLPTR_RETURN_RESULT(callable, "Failed to register a callable to the supplied scope.", nullptr);

    callable->implementation.nativeFunction = callback;

    return callable;
}

/*
 * Registers a Dara AST function.
 *
 * The AST remains owned by the program's AST tree.
 */
callable_T* scopeRegisterDaraFunction(scope_T* scope, const char* qualifiedName, ast_T* functionDefinition) {
    IF_NULLPTR_RETURN_RESULT(functionDefinition, "Provided dara function definition is nullptr", nullptr);

    callable_T* callable = scopeRegisterCallable(scope, qualifiedName, CALLABLE_DARA);
    
    IF_NULLPTR_RETURN_RESULT(callable, "Failed to register callable in provided scope", nullptr);

    callable->implementation.functionDefinition = functionDefinition;

    return callable;
}

/*
 * Searches the current scope and its parent scopes for a callable.
 */
callable_T* scopeGetCallable(scope_T* scope,const char* qualifiedName) {
    IF_NULLPTR_RETURN_RESULT(scope, "Provided scope is nullptr.", nullptr);
    IF_NULLPTR_RETURN_RESULT(qualifiedName, "Provided qualifiedName is nullptr", nullptr);
    
    PROFILE_CALLABLE_LOOKUP();
    
    size_t depth = 0;
    
    for (scope_T* currentScope = scope; currentScope != NULL; currentScope = currentScope->parent) {
		PROFILE_CALLABLE_SCOPE(++depth);
		
		for (size_t i = 0; i < currentScope->callablesSize; ++i) {
			callable_T* callable = currentScope->callables[i];
			
			PROFILE_CALLABLE_COMPARE();
			
			if (String_compare(callable->name, qualifiedName)) {
				return callable;
			}
		}
	}
	
	return nullptr;
}

static variable_T* scopeAddVariableWithOwnership(scope_T* scope, const char* name, value_T* value, bool ownsValue) {
    variable_T* var = Memory_new_zero(variable_T);
    
    IF_NULLPTR_RETURN_RESULT(var, "Failed to allocate memory for variable", nullptr);
	
	var->name = Memory_alloc_zero(char, String_length(name) + 1);

    if (var->name == nullptr) {
        Memory_free(var);
        return nullptr;
    }
	
    String_copy(var->name, name);

    var->value = value;
    var->ownsValue = ownsValue;
	
	variable_T** variables = Memory_realloc(scope->variables, scope->variablesSize + 1);

    if (variables == nullptr) {
        Memory_free(var->name);
        Memory_free(var);
        return nullptr;
    }

    scope->variables = variables;
    scope->variables[scope->variablesSize] = var;
    scope->variablesSize++;

    return var;
}

variable_T* scopeAddVariable(scope_T* scope, const char* name, value_T* value) {
    return scopeAddVariableWithOwnership(scope, name, value, true);
}

variable_T* scopeAddReferenceVariable(scope_T* scope, const char* name, value_T* value) {
	return scopeAddVariableWithOwnership(scope, name, value, false);
}

variable_T* scopeGetVariable(scope_T* scope, const char* name) {
    IF_NULLPTR_RETURN_RESULT(scope, "Provided scope to retreive variable is nullptr.", nullptr);
    IF_NULLPTR_RETURN_RESULT(name, "Provided name to retreive variable is nullptr.", nullptr);
    
    PROFILE_VARIABLE_LOOKUP();

	size_t depth = 0;

	for (scope_T* currentScope = scope; currentScope != nullptr; currentScope = currentScope->parent) {

		PROFILE_VARIABLE_SCOPE(++depth);
		
		// Search variables in reverse registration order.
		for (size_t i = currentScope->variablesSize; i-- > 0;) {
			variable_T* variable = currentScope->variables[i];

            PROFILE_VARIABLE_COMPARE();

            if (String_compare(variable->name, name)) {
                return variable;
            }
		}
	}

    return nullptr;
}

variable_T* scopeAddConstant(scope_T* scope, const char* name, value_T* value) {
	variable_T* var = scopeAddVariableWithOwnership(scope, name, value, true);
	
	if (var != nullptr) var->isReadOnly = true;
	
	return var;
}

void scopeRemoveVariables(scope_T* scope, size_t count) {	
	IF_NULLPTR_RETURN(scope, "Provided scope to remove variables from is nullptr.");
	
	if (count > scope->variablesSize) count = scope->variablesSize;
	
	for (size_t i = 0; i < count; ++i) {
		
		size_t index = scope->variablesSize - 1;

		variable_T* variable = scope->variables[index];

		Memory_free(variable->name);
		if (variable->ownsValue) valueFree(variable->value);
		Memory_free(variable);

		scope->variablesSize -= 1;
	}

	if (scope->variablesSize == 0) {
		Memory_free(scope->variables);
		scope->variables = nullptr;
	}
	else {
		variable_T** variables = Memory_realloc(scope->variables, scope->variablesSize);

		if (variables != nullptr) {
			scope->variables = variables;
		}
	}
}

ast_T* scopeAddConstructDefinition(scope_T* scope, ast_T* constructDef) {
	IF_NULLPTR_RETURN_RESULT(scope, "Provided scope to add construct defintion is nullptr", nullptr);
	IF_NULLPTR_RETURN_RESULT(constructDef, "Provided construct definition to add to scope is nullptr", nullptr);
	
	scope->constructDefinitions = Memory_realloc(scope->constructDefinitions, scope->constructDefinitionsSize + 1);
	
	IF_NULLPTR_RETURN_RESULT(scope->constructDefinitions, "Failed to reallocate the scopes construct definition array", nullptr);
	
	scope->constructDefinitions[scope->constructDefinitionsSize] = constructDef;
	
	scope->constructDefinitionsSize += 1;
	
	return constructDef;
}

ast_T* scopeGetConstructDefinition(scope_T* scope, const char* constructName) {
	IF_NULLPTR_RETURN_RESULT(constructName, "Provided constuct name to retreive construct from scope is nullptr.", nullptr);
	
	scope_T* currentScope = scope;
	
	// depth traversal
	while (currentScope != nullptr) {
		for (size_t i = 0; i < currentScope->constructDefinitionsSize; ++i) {
			ast_T* constructDef = currentScope->constructDefinitions[i];
			
			if (String_compare(constructDef->constructDefinitionName, constructName)) {
				return constructDef;
			}
		}
		
		currentScope = currentScope->parent;
	}
	
	return nullptr;
}

ast_T* scopeAddNamespaceDefinition(scope_T* scope, ast_T* namespaceDef) {
	ast_T** definitions = Memory_realloc(scope->namespaceDefinitions, scope->namespaceDefinitionsSize + 1);

	IF_NULLPTR_RETURN_RESULT(definitions, "Failed to realloc namespace definitions belonging to provided scope.", nullptr);

	scope->namespaceDefinitions = definitions;
	scope->namespaceDefinitions[scope->namespaceDefinitionsSize] = namespaceDef;
	scope->namespaceDefinitionsSize++;

	return namespaceDef;
}

ast_T* scopeGetNamespaceDefinition(scope_T* scope, const char* namespaceName) {
	scope_T* currentScope = scope;
	
	// depth traversal
    while (currentScope != nullptr) {
		for (size_t i = 0; i < currentScope->namespaceDefinitionsSize; ++i) {
			ast_T* namespaceDef = currentScope->namespaceDefinitions[i];

			if (String_compare(namespaceDef->namespaceDefinitionName, namespaceName)) {
				return namespaceDef;
			}
		}
		
		currentScope = currentScope->parent;
	}

    return nullptr;
}

ast_T* scopeGetQualifiedConstructDefinition(scope_T* scope, const char* qualifiedName) {
	IF_NULLPTR_RETURN_RESULT(scope, "Provided scope to retreive qualified construct definition is nullptr.", nullptr);
	IF_NULLPTR_RETURN_RESULT(qualifiedName, "Provided qualified name to find in scope construct definitions is nullptr.", nullptr);
    if (qualifiedName[0] == '\0') {
		LOG_ERROR("Provided qualified name is empty.");
        return nullptr;
    }

    scope_T* currentScope = scope;
    const char* name = qualifiedName;
    const char* separator;

    while ((separator = String_first_occurence(':', name)) != nullptr) {
        size_t namespaceNameLength = separator - name;

        // Reject empty namespace segments, e.g. std:array.
        if (namespaceNameLength == 0) {
            return nullptr;
        }
		
		char* namespaceName = Memory_alloc_zero(char, namespaceNameLength + 1);

        IF_NULLPTR_RETURN_RESULT(namespaceName, "Failed to allocate memory for namespace name.", nullptr);
		
		Memory_copy_array(namespaceName, name, char, namespaceNameLength);

        ast_T* namespaceDefinition = scopeGetNamespaceDefinition(currentScope, namespaceName);

        Memory_free(namespaceName);
        
        if (namespaceDefinition == nullptr) { return nullptr; } // ignore namespace issues when solving std:array or std:timer (builtins)
			
        IF_NULLPTR_RETURN_RESULT(namespaceDefinition->namespaceDefinitionScope, "The scope the definition supposedly lives in doesn't exist", nullptr);

        // Continue searching inside this namespace's scope.
        currentScope = namespaceDefinition->namespaceDefinitionScope;
        name = separator + 1;

        if (*name == '\0') {
            return nullptr;
        }
    }

    // The final segment is the construct name.
    return scopeGetConstructDefinition(currentScope, name);
}
