#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "include/lexer.h"
#include "include/parser.h"
#include "include/visitor.h"
#include "include/value.h"
#include "include/scope.h"
#include "include/builtin_registry.h"
#include "include/profiler.h"

#include "ctools/file_handling.h"
#include "ctools/error_handling.h"

int main(int argc, char* argv[]) {
	IF_ERROR_RETURN_RESULT(argc < 2, "Usage: dara {FILENAME}\n", 1);
	
	// read in the program contents
	File program_file;
	File_zero_set(&program_file);
	File_set_name(&program_file, argv[1]);
	File_read_contents(&program_file);
	
	moduleRegistry_T* modules = moduleRegistryInit();
	builtinRegisterModules(modules);
	
	// prepare the lexer with the contents of the program file
	lexer_T* lexer = lexerInit(program_file.contents, program_file.name);
	
	// parser loads the modules before building the ast or anything
	parser_T* parser = parserInit(lexer, modules);
	
	parser->fileName = program_file.name;
	ast_T* root = parserParse(parser, parser->scope);
	visitor_T* visitor = visitorInit();
	visitor->modules = modules;
	visitor->fileName = program_file.name;

	value_T* result = visitorVisit(visitor, root);
	valueFree(result);
	visitorFree(visitor);
	astFree(root);
	parserFree(parser);
	lexerFree(lexer);
	moduleRegistryFree(modules);
	
	#ifdef PROFILE
		profilerReport(stderr);
	#endif

	return 0;
}
