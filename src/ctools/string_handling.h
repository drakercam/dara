#ifndef STRING_HANDLING_H
#define STRING_HANDLING_H

#include <string.h>

// string operations

#define String_length(s) (strlen((s)))
#define String_copy(s1, s2) (strcpy((s1), (s2))) 
#define String_compare(s1, s2) (strcmp((s1), (s2)) == 0)
#define String_compare_n(s1, s2, n) (strncmp((s1), (s2), n) == 0)
#define String_cat(s1, s2) (strcat(s1, s2))
#define String_first_occurence(c, s) (strchr(s, c))
#define String_to_double(s, endptr) (strtod(s, endptr))
#define String_to_float(s, endptr) (strtof(s, endptr))
#define String_to_long_double(s, endptr) (strtold(s, endptr))


// single char operations
#define Char_is_char(c1, c2) (c1 == c2)	// checks if c1 is c2
#define Char_is_space(c) (isspace((unsigned char)c))
#define Char_is_digit(c) (isdigit((unsigned char)c))
#define Char_is_alpha(c) (isalpha((unsigned char)c))
#define Char_is_alnum(c) (isalnum((unsigned char)c))

#endif
