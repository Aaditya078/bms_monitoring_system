#include "bms.h"

#include <math.h>
#include <string.h>

/* Validates battery readings before they are processed or stored. */
BmsError bms_validate_reading(const BmsReading *reading)
{
    double cell_voltage_sum = 0.0;
    double allowed_difference;
    size_t index;

    /* Check for a NULL pointer. */
    if (reading == NULL) {
    return BMS_ERROR_INVALID_ARGUMENT;
    }

    /* Validate the reading ID and number of cells. */
    if (reading->id == 0U || reading->cell_count == 0U ||reading->cell_count > BMS_MAX_CELLS) {
    return BMS_ERROR_INVALID_READING;
    }

    /* Reject NaN and infinite sensor values. */
    if (!isfinite(reading->pack_voltage_v) ||!isfinite(reading->pack_current_a) ||!isfinite(reading->temperature_c)) 
    {
     return BMS_ERROR_INVALID_READING;
    }

    /* Check pack voltage, current, and temperature limits. */
    if (reading->pack_voltage_v <= 0.0 ||reading->pack_voltage_v > BMS_MAX_PACK_VOLTAGE_V ||fabs(reading->pack_current_a) > BMS_MAX_ABS_CURRENT_A ||reading->temperature_c < BMS_MIN_TEMPERATURE_C ||reading->temperature_c > BMS_MAX_TEMPERATURE_C)
        {
        return BMS_ERROR_INVALID_READING;
    }

    /* Validate each cell voltage and calculate their total. */
    for (index = 0U; index < reading->cell_count; ++index) {
        double cell_voltage = reading->cell_voltage_v[index];

        if (!isfinite(cell_voltage) || cell_voltage <= 0.0 ||cell_voltage > BMS_MAX_CELL_INPUT_V) {
        return BMS_ERROR_INVALID_READING;
        }

        cell_voltage_sum += cell_voltage;
    }

    /* Check whether pack voltage approximately matches the sum of cell voltages. */
    allowed_difference = fmax(BMS_PACK_VOLTAGE_TOLERANCE_V,cell_voltage_sum * 0.05);
    if (fabs(reading->pack_voltage_v - cell_voltage_sum) > allowed_difference) {
    return BMS_ERROR_INVALID_READING;
    }

    return BMS_OK;
}

/* Calculates battery parameters and determines its health status. */
BmsError bms_evaluate_reading(BmsReading *reading)
{
    double absolute_current;
    size_t index;
    BmsError validation_result;
    BmsHealthStatus status = BMS_STATUS_NORMAL;

    validation_result = bms_validate_reading(reading);
    if (validation_result != BMS_OK) {
    return validation_result;
    }

    /* Initialize minimum and maximum cell voltage using the first cell. */
    reading->min_cell_voltage_v = reading->cell_voltage_v[0];
    reading->max_cell_voltage_v = reading->cell_voltage_v[0];

      /* Find the minimum and maximum cell voltages. */
    for (index = 1U; index < reading->cell_count; ++index) {
    if (reading->cell_voltage_v[index] < reading->min_cell_voltage_v)
     {reading->min_cell_voltage_v = reading->cell_voltage_v[index];
    }
    if (reading->cell_voltage_v[index] > reading->max_cell_voltage_v) 
    { reading->max_cell_voltage_v = reading->cell_voltage_v[index];
    }
    }

      /* Calculate cell imbalance, power, and absolute current. */
    reading->cell_imbalance_v = reading->max_cell_voltage_v -reading->min_cell_voltage_v;
    reading->power_w = reading->pack_voltage_v * reading->pack_current_a;
    absolute_current = fabs(reading->pack_current_a);

    /* Check critical conditions first, then warning conditions. */
    if (reading->min_cell_voltage_v < BMS_CELL_CRITICAL_LOW_V ||
        reading->max_cell_voltage_v > BMS_CELL_CRITICAL_HIGH_V ||
        reading->temperature_c >= BMS_TEMP_CRITICAL_C ||
        absolute_current >= BMS_CURRENT_CRITICAL_A ||
        reading->cell_imbalance_v > BMS_IMBALANCE_CRITICAL_V) {
        status = BMS_STATUS_CRITICAL;
    } else if (reading->min_cell_voltage_v < BMS_CELL_WARNING_LOW_V ||
               reading->max_cell_voltage_v > BMS_CELL_WARNING_HIGH_V ||
               reading->temperature_c >= BMS_TEMP_WARNING_C ||
               absolute_current >= BMS_CURRENT_WARNING_A ||
               reading->cell_imbalance_v > BMS_IMBALANCE_WARNING_V) {
        status = BMS_STATUS_WARNING;
    }

    reading->status = status;
    return BMS_OK;
}

/* Validates and adds a new reading to the records array. */
BmsError bms_add_reading(BmsReading records[], size_t *count,const BmsReading *new_reading)
{
    BmsReading evaluated_reading;
    size_t existing_index;
    BmsError result;

    if (records == NULL || count == NULL || new_reading == NULL) {
        return BMS_ERROR_INVALID_ARGUMENT;
    }

    if (*count > BMS_MAX_READINGS) {
        return BMS_ERROR_INVALID_ARGUMENT;
    }
    if (*count >= BMS_MAX_READINGS) {
        return BMS_ERROR_CAPACITY_FULL;
    }

     /* Prevent duplicate reading IDs. */
    result = bms_find_reading(records, *count, new_reading->id, &existing_index);
    if (result == BMS_OK) {
        return BMS_ERROR_DUPLICATE_ID;
    }
    if (result != BMS_ERROR_NOT_FOUND) {
        return result;
    }

    /* Evaluate the reading before storing it. */
    evaluated_reading = *new_reading;
    result = bms_evaluate_reading(&evaluated_reading);
    if (result != BMS_OK) {
        return result;
    }

    records[*count] = evaluated_reading;
    ++(*count);
    return BMS_OK;
}

/* Searches for a battery reading using its unique ID. */
BmsError bms_find_reading(const BmsReading records[], size_t count,unsigned int id, size_t *found_index)
{
    size_t index;

    if ((records == NULL && count != 0U) || found_index == NULL || id == 0U ||
        count > BMS_MAX_READINGS) {
        return BMS_ERROR_INVALID_ARGUMENT;
    }

    /* Search each stored record until the matching ID is found. */
    for (index = 0U; index < count; ++index) {
        if (records[index].id == id) {
            *found_index = index;
            return BMS_OK;
        }
    }

    return BMS_ERROR_NOT_FOUND;
}

/* Converts the battery health enum into readable text. */
const char *bms_status_to_string(BmsHealthStatus status)
{
    switch (status) {
        case BMS_STATUS_NORMAL:
            return "NORMAL";
        case BMS_STATUS_WARNING:
            return "WARNING";
        case BMS_STATUS_CRITICAL:
            return "CRITICAL";
        default:
            return "UNKNOWN";
    }
}

/* Converts error codes into readable messages. */
const char *bms_error_to_string(BmsError error)
{
    switch (error) {
        case BMS_OK:
            return "Success";
        case BMS_ERROR_INVALID_ARGUMENT:
            return "Invalid function argument";
        case BMS_ERROR_INVALID_READING:
            return "Invalid battery reading";
        case BMS_ERROR_DUPLICATE_ID:
            return "A reading with this ID already exists";
        case BMS_ERROR_CAPACITY_FULL:
            return "Maximum reading capacity reached";
        case BMS_ERROR_NOT_FOUND:
            return "Reading not found";
        case BMS_ERROR_FILE_OPEN:
            return "Could not open data file";
        case BMS_ERROR_FILE_READ:
            return "Could not read data file";
        case BMS_ERROR_FILE_WRITE:
            return "Could not write data file";
        case BMS_ERROR_FILE_FORMAT:
            return "Data file contains an invalid record";
        default:
            return "Unknown error";
    }
}
