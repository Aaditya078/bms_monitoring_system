#include "input.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Skips spaces and tabs at the beginning of the input string. */
static const char *skip_leading_space(const char *text)
{
    while (isspace((unsigned char)*text) != 0) {
        ++text;
    }
    return text;
}

/* Checks whether only whitespace remains after a number. */
static bool has_only_trailing_space(const char *text)
{
    while (isspace((unsigned char)*text) != 0) {
        ++text;
    }
    return *text == '\0';
}

/* Reads a line safely and handles input that exceeds the buffer size. */
InputResult input_read_line(const char *prompt, char *buffer, size_t buffer_size)
{
    size_t length;

    if (buffer == NULL || buffer_size < 2U) {
        return INPUT_INVALID;
    }

    if (prompt != NULL) {
        (void)printf("%s", prompt);
        (void)fflush(stdout);
    }

    if (fgets(buffer, (int)buffer_size, stdin) == NULL) {
        return INPUT_END_OF_INPUT;
    }

    length = strlen(buffer);
    if (length > 0U && buffer[length - 1U] == '\n') {
        buffer[length - 1U] = '\0';
        if (length > 1U && buffer[length - 2U] == '\r') {
            buffer[length - 2U] = '\0';
        }
        return INPUT_OK;
    }

    if (!feof(stdin)) {
        int character;
        while ((character = getchar()) != '\n' && character != EOF) {
            /* Discard the remainder of an overlong input line. */
        }
        buffer[0] = '\0';
        return INPUT_INVALID;
    }

    return INPUT_OK;
}

/* Converts a string into an unsigned integer with input validation. */
bool input_parse_unsigned(const char *text, unsigned int *value)
{
    char *end_pointer;
    unsigned long parsed_value;

    if (text == NULL || value == NULL) {
        return false;
    }

    text = skip_leading_space(text);
    if (*text == '\0' || *text == '-') {
        return false;
    }

    errno = 0;
    parsed_value = strtoul(text, &end_pointer, 10);
    if (errno != 0 || end_pointer == text ||
        !has_only_trailing_space(end_pointer) ||
        parsed_value > (unsigned long)UINT_MAX) {
        return false;
    }

    *value = (unsigned int)parsed_value;
    return true;
}

/* Converts a string into a double and rejects invalid or non-finite values. */
bool input_parse_double(const char *text, double *value)
{
    char *end_pointer;
    double parsed_value;

    if (text == NULL || value == NULL) {
        return false;
    }

    text = skip_leading_space(text);
    if (*text == '\0') {
        return false;
    }

    errno = 0;
    parsed_value = strtod(text, &end_pointer);
    if (errno != 0 || end_pointer == text ||
        !has_only_trailing_space(end_pointer) || !isfinite(parsed_value)) {
        return false;
    }

    *value = parsed_value;
    return true;
}
