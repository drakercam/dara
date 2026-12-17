#include "include/token.h"
#include <stdlib.h>
#include <stddef.h>

#include "ctools/memory_handling.h"
#include "ctools/error_handling.h"

token_T* tokenInit(int type, char* value) {
	token_T* token = Memory_new_zero(token_T);
	
	IF_NULLPTR_RETURN_RESULT(token, "Failed to allocate token.", nullptr);
	
	token->type = type;
	token->value = value;
	return token;
}

void tokenFree(token_T* token) {
	if (token == nullptr) return;
	Memory_free(token->value);
	Memory_free(token);
}
