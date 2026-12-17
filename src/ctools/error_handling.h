#ifndef ERROR_HANDLING_H
#define ERROR_HANDLING_H

#include <stddef.h>
#include <stdio.h>

#define LOG_ERROR(message) \
	fprintf(stderr, "[ERROR] %s\n", message)
	
#define LOG_WARNING(message) \
	fprintf(stderr, "[WARNING] %s\n", message)

#define LOG_INFO(message) \
	fprintf(stderr, "[INFO] %s\n", message)
	
// formatting logging
#define ERROR_FORMAT(format, ...) \
	fprintf(stderr, "[ERROR] " format "\n" __VA_OPT__(,) __VA_ARGS__)
	
#define WARNING_FORMAT(format, ...) \
	fprintf(stderr, "[WARNING] " format "\n" __VA_OPT__(,) __VA_ARGS__)

#define INFO_FORMAT(format, ...) \
	fprintf(stderr, "[INFO] " format "\n" __VA_OPT__(,) __VA_ARGS__)

// return if a pointer is null.
#define IF_NULLPTR_RETURN(pointer, message) \
	do { \
		if ((pointer) == nullptr) { \
			LOG_ERROR(message); \
			return; \
		} \
	} while (0)

// return a specified value if a pointer is null
#define IF_NULLPTR_RETURN_RESULT(pointer, message, result) \
	do { \
		if ((pointer) == nullptr) { \
			LOG_ERROR(message); \
			return (result); \
		} \
	} while (0)
	
// exit with a specified code if a pointer is nullptr
#define IF_NULLPTR_EXIT(pointer, message, code) \
	do { \
		if ((pointer) == nullptr) { \
			LOG_ERROR(message); \
			exit(code); \
		} \
	} while (0)
	
// log error based on condition
#define IF_ERROR(condition, message) \
	do { \
		if (condition) { \
			LOG_ERROR(message); \
		} \
	} while (0)
	
// log error based on condition and return
#define IF_ERROR_RETURN(condition, message) \
	do { \
		if (condition) { \
			LOG_ERROR(message); \
			return; \
		} \
	} while (0)

// log error based on condition and return a result
#define IF_ERROR_RETURN_RESULT(condition, message, result) \
	do { \
		if (condition) { \
			LOG_ERROR(message); \
			return (result); \
		} \
	} while (0)

// log error based on condition and exit with code
#define IF_ERROR_EXIT_WITH_CODE(condition, message, code) \
	do { \
		if (condition) { \
			LOG_ERROR(message); \
			exit(code); \
		} \
	} while (0)

#endif
