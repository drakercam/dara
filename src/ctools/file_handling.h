#ifndef FILE_HANDLING_H
#define FILE_HANDLING_H

typedef struct File {
	char* name;
	char* contents;
	long length;
} File;

void File_zero_set(File* f);
void File_set_name(File* file, const char* name);
void File_read_contents(File* f);
void File_free(File* f);

#endif
