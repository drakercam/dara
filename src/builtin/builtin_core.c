#include "../include/builtin_registry.h"
#include "../include/builtin_functions.h"

#include <stdio.h>
#include <inttypes.h>

/*  ////////////////////////////////
 * 	Key Builtin functions for dara
 */ ////////////////////////////////

/*
 * Evaluates and prints each argument, then frees its evaluated value.
 */
 
static value_T* builtinFunctionTypeofAdapter(visitor_T* visitor, ast_T** args, int argsSize) {
	if (argsSize != 1) {
		visitorReportDiagnostic(
			visitor,
			argsSize > 0 ? args[0] : NULL,
			"E2033",
			"typeof expects exactly one argument."
		);

		return NULL;
	}

	return builtinFunctionTypeof(visitor, args[0]);
}
 
value_T* builtinFunctionPrint(visitor_T* visitor, ast_T** args, int argsSize) {
	for (int i = 0; i < argsSize; ++i) {
		value_T* value = visitorVisit(visitor, args[i]);
		
		if (value == (void*)0) {
			continue;
		}
		
		switch (value->type) {
			
			case VALUE_NULL:
				printf("noval ");
				break;
				
			case VALUE_INT:
				printf("%" PRId64 " ", value->intValue);
				break;

			case VALUE_FLOAT:
				printf("%g ", value->floatValue);
				break;
				
			case VALUE_BOOLEAN:
				printf("%s ", value->booleanValue ? "true" : "false");
				break;
			
			case VALUE_STRING:
				printf("%s ", value->stringValue);
				break;
				
			case VALUE_CONSTRUCT:
				printf("<construct> ");
				break;
				
			case VALUE_COLOR:
				printf("<color.r=%d, color.g=%d, color.b=%d, color.a=%d> ",
					value->colorValue.r, value->colorValue.g, value->colorValue.b, value->colorValue.a);
				break;
		}

		valueFree(value);
	}
	
	printf("\n");
	
	return (void*)0;
}

/*
 * Adds numeric arguments of the same type.
 */
value_T* builtinFunctionAdd(visitor_T* visitor, ast_T** args, int argsSize) {
    if (argsSize == 0) {
        return valueInitInt(0);
    }

    value_T* first = visitorVisit(visitor, args[0]);

    if (!first) {
        return (void*)0;
    }

    if (first->type != VALUE_INT && first->type != VALUE_FLOAT) {
		visitorReportDiagnostic(visitor, args[0], "E3001", "Expected numeric arguments.");
        valueFree(first);
        return (void*)0;
    }

    int64_t resultInt = 0;
    double resultFloat = 0.0;
    int resultType = first->type;

    if (resultType == VALUE_INT) {
        resultInt = first->intValue;
    } else {
        resultFloat = first->floatValue;
    }

    valueFree(first);

    for (int i = 1; i < argsSize; ++i) {
        value_T* value = visitorVisit(visitor, args[i]);

        if (value == (void*)0) {
            continue;
        }

        if (value->type != resultType) {
			visitorReportDiagnostic(visitor, args[i], "E3002", "Arguments must have matching numeric types.");
            valueFree(value);
            return (void*)0;
        }

        if (resultType == VALUE_INT) {
            resultInt += value->intValue;
        } else {
            resultFloat += value->floatValue;
        }

        valueFree(value);
    }

    if (resultType == VALUE_INT) {
        return valueInitInt(resultInt);
    }

    return valueInitFloat(resultFloat);
}

/*
 * 	Checks the type of a variable at runtime and returns a string containing the type name
 */
 
value_T* builtinFunctionTypeof(visitor_T* visitor, ast_T* node) {
	if (node->type != AST_VARIABLE && node->type != AST_MEMBER_ACCESS &&                                                                                                                                                         
        node->type != AST_FUNCTION_CALL && node->type != AST_METHOD_CALL &&                                                                                                                                                      
        node->type != AST_ARRAY_CONSTRUCTOR && node->type != AST_NUMBER &&                                                                                                                                                       
        node->type != AST_STRING && node->type != AST_BOOLEAN) 
    {                                                                                                                                                                 
        visitorReportDiagnostic(visitor, node, "E2012", "typeof expects an expression.");                                                                                                                                        
        return (void*)0;                                                                                                                                                                                                         
    }
	
	value_T* value = visitorVisit(visitor, node);
	
	if (!value) {
		valueFree(value);
		return (void*)0;
	}
	
	if (value->type == VALUE_NULL) {
		visitorReportDiagnostic(visitor, node, "E2013", "Variable is unitialized");
		valueFree(value);
		return (void*)0;
	}
	
	const char* typeNames[] = {                                                                                                                                                                                                  
        "noval",                                                                                                                                                                                                                  
        "int",                                                                                                                                                                                                                   
        "float",                                                                                                                                                                                                                 
        "string",                                                                                                                                                                                                                
        "boolean",                                                                                                                                                                                                               
        "construct",                                                                                                                                                                                                             
        "color",                                                                                                                                                                                                                 
        "array"                                                                                                                                                                                                                  
    };
    
    char typeBuffer[256];

    switch (value->type) {
		case VALUE_NULL:
			valueFree(value);																																																		
            return valueInitString("noval");                                                                                                                                                                                     
        case VALUE_INT:
			valueFree(value);
            return valueInitString("int");                                                                                                                                                                                       
        case VALUE_FLOAT:
            valueFree(value);                                                                                                                                                                                                    
            return valueInitString("float");                                                                                                                                                                                     
        case VALUE_STRING:
            valueFree(value);                                                                                                                                                                                                   
            return valueInitString("string");                                                                                                                                                                                    
        case VALUE_BOOLEAN:  
            valueFree(value);                                                                                                                                                                                                
            return valueInitString("boolean");                                                                                                                                                                                   
        case VALUE_COLOR:    
            valueFree(value);                                                                                                                                                                                                
            return valueInitString("color");
        case VALUE_CONSTRUCT:
            snprintf(
                typeBuffer,
                sizeof(typeBuffer),
                "construct '%s'",
                value->constructValue.name
                    ? value->constructValue.name
                    : "unknown"
            );
            break;

        case VALUE_ARRAY:
            snprintf(
                typeBuffer,
                sizeof(typeBuffer),
                "array '%s'",
                value->arrayValue && value->arrayValue->elementTypeName
                    ? value->arrayValue->elementTypeName
                    : "unknown"
            );
            break;

        default:
            visitorReportDiagnostic(
                visitor,
                node,
                "E2014",
                "Unsupported type."
            );
            valueFree(value);
            return (void*)0;
    }

    value_T* result = valueInitString(typeBuffer);
    valueFree(value);

    return result;
}

void builtinRegisterCore(scope_T* scope) {
	scopeRegisterNativeFunction(scope, "std:print", builtinFunctionPrint);
	scopeRegisterNativeFunction(scope, "std:typeof", builtinFunctionTypeofAdapter);
}
