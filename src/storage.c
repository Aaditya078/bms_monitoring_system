#include "storage.h"

#include <errno.h>
#include <math.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STORAGE_LINE_SIZE 1024U
#define STORAGE_FIELD_COUNT (5U + BMS_MAX_CELLS)

static const char *const CSV_HEADER =
    "id,pack_voltage_v,pack_current_a,temperature_c,cell_count,"
    "cell_1_v,cell_2_v,cell_3_v,cell_4_v,cell_5_v,cell_6_v\n";

static bool parse_unsigned_field(const char *text, unsigned int *value)
{
    char *end_pointer;
    unsigned long parsed_value;

    if (text == NULL || value == NULL || *text == '\0' || *text == '-') {
        return false;
    }

    errno = 0;
    parsed_value = strtoul(text, &end_pointer, 10);
    if (errno != 0 || end_pointer == text || *end_pointer != '\0' ||
        parsed_value > UINT_MAX) {
        return false;
    }

    *value = (unsigned int)parsed_value;
    return true;
}

static bool parse_size_field(const char *text, size_t *value)
{
    unsigned int parsed_value;

    if (!parse_unsigned_field(text, &parsed_value)) {
        return false;
    }

    *value = (size_t)parsed_value;
    return true;
}

static bool parse_double_field(const char *text, double *value)
{
    char *end_pointer;
    double parsed_value;

    if (text == NULL || value == NULL || *text == '\0') {
        return false;
    }

    errno = 0;
    parsed_value = strtod(text, &end_pointer);
    if (errno != 0 || end_pointer == text || *end_pointer != '\0' ||
        !isfinite(parsed_value)) {
        return false;
    }

    *value = parsed_value;
    return true;
}

static BmsError parse_record_line(char *line, BmsReading *reading)
{
    char *tokens[STORAGE_FIELD_COUNT];
    char *token;
    size_t token_count = 0U;
    size_t index;

    token = strtok(line, ",\r\n");
    while (token != NULL && token_count < STORAGE_FIELD_COUNT) {
        tokens[token_count] = token;
        ++token_count;
        token = strtok(NULL, ",\r\n");
    }

    if (token != NULL || token_count != STORAGE_FIELD_COUNT) {
        return BMS_ERROR_FILE_FORMAT;
    }

    memset(reading, 0, sizeof(*reading));
    if (!parse_unsigned_field(tokens[0], &reading->id) ||
        !parse_double_field(tokens[1], &reading->pack_voltage_v) ||
        !parse_double_field(tokens[2], &reading->pack_current_a) ||
        !parse_double_field(tokens[3], &reading->temperature_c) ||
        !parse_size_field(tokens[4], &reading->cell_count)) {
        return BMS_ERROR_FILE_FORMAT;
    }

    for (index = 0U; index < BMS_MAX_CELLS; ++index) {
        if (!parse_double_field(tokens[5U + index],&reading->cell_voltage_v[index])) {
            return BMS_ERROR_FILE_FORMAT;
        }
    }

    if (bms_evaluate_reading(reading) != BMS_OK) {
        return BMS_ERROR_FILE_FORMAT;
    }

    return BMS_OK;
}

BmsError bms_save_to_file(const char *filename,const BmsReading records[], size_t count)
{
    FILE *file;
    size_t index;

    if (filename == NULL || filename[0] == '\0' ||
        (records == NULL && count != 0U) || count > BMS_MAX_READINGS) {
        return BMS_ERROR_INVALID_ARGUMENT;
    }

    /* Validate the complete collection before truncating an existing data file. */
    for (index = 0U; index < count; ++index) {
        BmsReading checked_reading = records[index];
        size_t previous_index;

        if (bms_evaluate_reading(&checked_reading) != BMS_OK) {
            return BMS_ERROR_INVALID_READING;
        }
        for (previous_index = 0U; previous_index < index; ++previous_index) {
            if (records[previous_index].id == records[index].id) {
                return BMS_ERROR_DUPLICATE_ID;
            }
        }
    }

    file = fopen(filename, "w");
    if (file == NULL) {
        return BMS_ERROR_FILE_OPEN;
    }

    if (fputs(CSV_HEADER, file) == EOF) {
        (void)fclose(file);
        return BMS_ERROR_FILE_WRITE;
    }

    for (index = 0U; index < count; ++index) {
        BmsReading checked_reading = records[index];
        size_t cell_index;

        if (bms_evaluate_reading(&checked_reading) != BMS_OK) {
            (void)fclose(file);
            return BMS_ERROR_INVALID_READING;
        }

        if (fprintf(file, "%u,%.6f,%.6f,%.6f,%zu",
            checked_reading.id,
             checked_reading.pack_voltage_v,
            checked_reading.pack_current_a,
            checked_reading.temperature_c,
            checked_reading.cell_count) < 0) {
            (void)fclose(file);
            return BMS_ERROR_FILE_WRITE;
        }

        for (cell_index = 0U; cell_index < BMS_MAX_CELLS; ++cell_index) {
            double voltage = cell_index < checked_reading.cell_count
                                 ? checked_reading.cell_voltage_v[cell_index]
                                 : 0.0;
            if (fprintf(file, ",%.6f", voltage) < 0) {
                (void)fclose(file);
                return BMS_ERROR_FILE_WRITE;
            }
        }

        if (fputc('\n', file) == EOF) {
            (void)fclose(file);
            return BMS_ERROR_FILE_WRITE;
        }
    }

    if (fclose(file) != 0) {
        return BMS_ERROR_FILE_WRITE;
    }

    return BMS_OK;
}

BmsError bms_load_from_file(const char *filename,BmsReading records[], size_t capacity,size_t *loaded_count)
{
    FILE *file;
    char line[STORAGE_LINE_SIZE];
    BmsReading temporary_records[BMS_MAX_READINGS];
    size_t temporary_count = 0U;

    if (filename == NULL || filename[0] == '\0' || records == NULL ||
        loaded_count == NULL || capacity > BMS_MAX_READINGS) {
        return BMS_ERROR_INVALID_ARGUMENT;
    }

    *loaded_count = 0U;
    file = fopen(filename, "r");
    if (file == NULL) {
        return errno == ENOENT ? BMS_OK : BMS_ERROR_FILE_OPEN;
    }

    if (fgets(line, (int)sizeof(line), file) == NULL) {
        if (ferror(file) != 0) {
            (void)fclose(file);
            return BMS_ERROR_FILE_READ;
        }
        (void)fclose(file);
        return BMS_OK;
    }

    if (strcmp(line, CSV_HEADER) != 0) {
        (void)fclose(file);
        return BMS_ERROR_FILE_FORMAT;
    }
    while (fgets(line, (int)sizeof(line), file) != NULL) {
        BmsReading reading;
        BmsError parse_result;
        size_t duplicate_index;

        if (strchr(line, '\n') == NULL && !feof(file)) {
            (void)fclose(file);
            return BMS_ERROR_FILE_FORMAT;
        }

        parse_result = parse_record_line(line, &reading);
        if (parse_result != BMS_OK) {
            (void)fclose(file);
            return parse_result;
        }

        if (bms_find_reading(temporary_records, temporary_count, reading.id,&duplicate_index) == BMS_OK) {
            (void)fclose(file);
            return BMS_ERROR_FILE_FORMAT;
        }

        if (temporary_count >= capacity ||
            temporary_count >= BMS_MAX_READINGS) {
            (void)fclose(file);
            return BMS_ERROR_CAPACITY_FULL;
        }

        temporary_records[temporary_count] = reading;
        ++temporary_count;
    }

    if (ferror(file) != 0) {
        (void)fclose(file);
        return BMS_ERROR_FILE_READ;
    }

    if (fclose(file) != 0) {
        return BMS_ERROR_FILE_READ;
    }

    memcpy(records, temporary_records, temporary_count * sizeof(records[0]));
    *loaded_count = temporary_count;
    return BMS_OK;
}
