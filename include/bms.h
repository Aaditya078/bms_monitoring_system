#ifndef BMS_H
#define BMS_H

#include <stddef.h>

#ifdef __cplusplus            /* Allows C functions to be used from C++ test files. */
extern "C" {
#endif

#define BMS_MAX_CELLS 6U
#define BMS_MAX_READINGS 1000U
#define BMS_MAX_PACK_VOLTAGE_V 80.0
#define BMS_MAX_ABS_CURRENT_A 100.0
#define BMS_MIN_TEMPERATURE_C (-40.0)
#define BMS_MAX_TEMPERATURE_C 125.0
#define BMS_MAX_CELL_INPUT_V 5.0
#define BMS_PACK_VOLTAGE_TOLERANCE_V 0.5

/* Demonstration thresholds only; real limits depend on cell chemistry and pack design. */
#define BMS_CELL_CRITICAL_LOW_V 2.8
#define BMS_CELL_WARNING_LOW_V 3.2
#define BMS_CELL_WARNING_HIGH_V 4.15
#define BMS_CELL_CRITICAL_HIGH_V 4.25
#define BMS_TEMP_WARNING_C 45.0
#define BMS_TEMP_CRITICAL_C 60.0
#define BMS_CURRENT_WARNING_A 40.0
#define BMS_CURRENT_CRITICAL_A 50.0
#define BMS_IMBALANCE_WARNING_V 0.10
#define BMS_IMBALANCE_CRITICAL_V 0.20

/* Represents the overall battery health condition. */
typedef enum {
    BMS_STATUS_NORMAL = 0,
    BMS_STATUS_WARNING,
    BMS_STATUS_CRITICAL
} BmsHealthStatus;

/* Error codes returned by BMS functions. */
typedef enum {
    BMS_OK = 0,
    BMS_ERROR_INVALID_ARGUMENT,
    BMS_ERROR_INVALID_READING,
    BMS_ERROR_DUPLICATE_ID,
    BMS_ERROR_CAPACITY_FULL,
    BMS_ERROR_NOT_FOUND,
    BMS_ERROR_FILE_OPEN,
    BMS_ERROR_FILE_READ,
    BMS_ERROR_FILE_WRITE,
    BMS_ERROR_FILE_FORMAT
} BmsError;

// Stores sensor measurements and calculated battery parameters //
typedef struct {
    unsigned int id;
    double pack_voltage_v;
    double pack_current_a;
    double temperature_c;
    size_t cell_count;
    double cell_voltage_v[BMS_MAX_CELLS];

    /* Values calculated by bms_evaluate_reading(). */
    double min_cell_voltage_v;
    double max_cell_voltage_v;
    double cell_imbalance_v;
    double power_w;
    BmsHealthStatus status;
} BmsReading;

// Stores statistics calculated from multiple readings. //
typedef struct {
    size_t total_readings;
    size_t normal_count;
    size_t warning_count;
    size_t critical_count;
    double average_pack_voltage_v;
    double average_temperature_c;
    double maximum_absolute_current_a;
} BmsSummary;

BmsError bms_validate_reading(const BmsReading *reading);
BmsError bms_evaluate_reading(BmsReading *reading);
BmsError bms_add_reading(BmsReading records[], size_t *count,const BmsReading *new_reading);
BmsError bms_find_reading(const BmsReading records[], size_t count, unsigned int id, size_t *found_index);
const char *bms_status_to_string(BmsHealthStatus status);
const char *bms_error_to_string(BmsError error);

#ifdef __cplusplus        // Ends C++ compatibility block. //
}
#endif

#endif
