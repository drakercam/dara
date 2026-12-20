#ifndef STRING_HANDLING_H
#define STRING_HANDLING_H

#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>

// string operations

#define String_length(s) (strlen((s)))
#define String_copy(s1, s2) (strcpy((s1), (s2)))
#define String_compare(s1, s2) (strcmp((s1), (s2)) == 0)
#define String_compare_n(s1, s2, n) (strncmp((s1), (s2), (n)) == 0)
#define String_cat(s1, s2) (strcat((s1), (s2)))
#define String_first_occurence(c, s) (strchr((s), (c)))
#define String_last_occurence(c, s) (strrchr((s), (c)))

#define String_to_double(s, endptr) (strtod((s), (endptr)))
#define String_to_float(s, endptr) (strtof((s), (endptr)))
#define String_to_long_double(s, endptr) (strtold((s), (endptr)))

// extended string operations

static inline bool String_ends_with(const char* string, const char* suffix) {
	size_t stringLength = String_length(string);
	size_t suffixLength = String_length(suffix);

	return stringLength >= suffixLength && String_compare(string + stringLength - suffixLength, suffix);
}

static inline const char* String_basename(const char* path) {
	const char* separator = String_last_occurence('/', path);
	return separator == nullptr ? path : separator + 1;
}

static inline size_t String_length_without_suffix(const char* string, const char* suffix) {
	size_t length = String_length(string);
	size_t suffixLength = String_length(suffix);

	return String_ends_with(string, suffix) ? length - suffixLength : length;
}

static inline void String_copy_n(char* destination, const char* source, size_t length) {
	memcpy(destination, source, length);
	destination[length] = '\0';
}

// single char operations
#define Char_is_char(c1, c2) ((c1) == (c2))
#define Char_is_space(c) (isspace((unsigned char)(c)))
#define Char_is_digit(c) (isdigit((unsigned char)(c)))
#define Char_is_alpha(c) (isalpha((unsigned char)(c)))
#define Char_is_alnum(c) (isalnum((unsigned char)(c)))

#endif
