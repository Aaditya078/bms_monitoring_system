#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus   /* Allows these C functions to be called from C++ test files. */
extern "C" {
#endif

/* Represents the result of an input operation. */
typedef enum {
    INPUT_OK = 0,
    INPUT_INVALID,
    INPUT_END_OF_INPUT
} InputResult;

/* Reads a line of input safely into the provided buffer. */
InputResult input_read_line(const char *prompt, char *buffer, size_t buffer_size);

/* Converts a string into an unsigned integer. */
bool input_parse_unsigned(const char *text, unsigned int *value);
/* Converts a string into a double-precision floating-point number. */
bool input_parse_double(const char *text, double *value);

#ifdef __cplusplus
}
#endif

#endif
