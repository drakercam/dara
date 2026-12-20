#include "file_handling.h"
#include "error_handling.h"
#include "memory_handling.h"

#include <stdlib.h>

void File_zero_set(File* f) {
	IF_NULLPTR_RETURN(f, "File is nullptr");
	f->name = nullptr;
	f->contents = nullptr;
	f->length = 0;
}

void File_set_name(File* file, const char* name) {
	IF_NULLPTR_RETURN(file, "File is nullptr");
	IF_NULLPTR_RETURN(name, "Name is nullptr");
	file->name = (char*)name;
}

void File_read_contents(File* f) {
	IF_NULLPTR_RETURN(f->name, "No file name provided.");

	FILE* file = fopen(f->name, "rb");

	IF_NULLPTR_RETURN(file, "File is nullptr, couldn't open.");

	// obtain the file length
	fseek(file, 0, SEEK_END);
	f->length = ftell(file);
	fseek(file, 0, SEEK_SET);

	f->contents = Memory_alloc_zero(char, f->length + 1);
	
	if (f->contents == nullptr) {
		LOG_ERROR("The file contents allocation failed.");
		fclose(file);
		return;
	}

	// extract the contents and null terminate
	fread(f->contents, 1, f->length, file);
	f->contents[f->length] = '\0';
	
	fclose(file);
}

void File_free(File* f) {
	IF_NULLPTR_RETURN(f, "File is nullptr");
	IF_NULLPTR_RETURN(f->contents, "File contents is nullptr");
	free(f->contents);
}
