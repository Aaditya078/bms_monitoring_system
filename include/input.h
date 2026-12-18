#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    INPUT_OK = 0,
    INPUT_INVALID,
    INPUT_END_OF_INPUT
} InputResult;

InputResult input_read_line(const char *prompt, char *buffer, size_t buffer_size);
bool input_parse_unsigned(const char *text, unsigned int *value);
bool input_parse_double(const char *text, double *value);

#ifdef __cplusplus
}
#endif

#endif
