#include "report.h"

#include <math.h>

BmsError bms_calculate_summary(const BmsReading records[], size_t count, BmsSummary *summary)
{
    size_t index;
    double voltage_sum = 0.0;
    double temperature_sum = 0.0;
    double maximum_absolute_current = 0.0;

    if (summary == NULL || (records == NULL && count != 0U) ||count > BMS_MAX_READINGS) 
    {
        return BMS_ERROR_INVALID_ARGUMENT;
    }

    summary->total_readings = count;
    summary->normal_count = 0U;
    summary->warning_count = 0U;
    summary->critical_count = 0U;
    summary->average_pack_voltage_v = 0.0;
    summary->average_temperature_c = 0.0;
    summary->maximum_absolute_current_a = 0.0;

    if (count == 0U) {
        return BMS_OK;
    }

    for (index = 0U; index < count; ++index) {
        voltage_sum += records[index].pack_voltage_v;
        temperature_sum += records[index].temperature_c;
        if (fabs(records[index].pack_current_a) > maximum_absolute_current) {
            maximum_absolute_current = fabs(records[index].pack_current_a);
        }

        switch (records[index].status) {
            case BMS_STATUS_NORMAL:
                ++summary->normal_count;
                break;
            case BMS_STATUS_WARNING:
                ++summary->warning_count;
                break;
            case BMS_STATUS_CRITICAL:
                ++summary->critical_count;
                break;
            default:
                return BMS_ERROR_INVALID_READING;
        }
    }

    summary->average_pack_voltage_v = voltage_sum / (double)count;
    summary->average_temperature_c = temperature_sum / (double)count;
    summary->maximum_absolute_current_a = maximum_absolute_current;
    return BMS_OK;
}

void bms_print_reading(FILE *stream, const BmsReading *reading)
{
    size_t index;

    if (stream == NULL || reading == NULL) {
        return;
    }

    (void)fprintf(stream, "\nReading ID: %u\n", reading->id);
    (void)fprintf(stream, "Pack voltage: %.2f V\n", reading->pack_voltage_v);
    (void)fprintf(stream, "Pack current : %.2f A\n", reading->pack_current_a);
    (void)fprintf(stream, "Temperature: %.2f C\n", reading->temperature_c);
    (void)fprintf(stream, "Power: %.2f W\n", reading->power_w);
    (void)fprintf(stream, "Cell count: %zu\n", reading->cell_count);
    (void)fprintf(stream, "Cell voltages:");
    for (index = 0U; index < reading->cell_count; ++index) {
        (void)fprintf(stream, " %.3f", reading->cell_voltage_v[index]);
    }
    (void)fprintf(stream, " V\n");
    (void)fprintf(stream, "Minimum cell: %.3f V\n", reading->min_cell_voltage_v);
    (void)fprintf(stream, "Maximum cell: %.3f V\n", reading->max_cell_voltage_v);
    (void)fprintf(stream, "Cell imbalance: %.3f V\n", reading->cell_imbalance_v);
    (void)fprintf(stream, "BMS status: %s\n",bms_status_to_string(reading->status));
}

void bms_print_summary(FILE *stream, const BmsSummary *summary)
{
    if (stream == NULL || summary == NULL) {
        return;
    }

    (void)fprintf(stream, "Total readings: %zu\n", summary->total_readings);
    (void)fprintf(stream, "Normal readings: %zu\n", summary->normal_count);
    (void)fprintf(stream, "Warning readings: %zu\n", summary->warning_count);
    (void)fprintf(stream, "Critical readings: %zu\n", summary->critical_count);
    (void)fprintf(stream, "Average pack voltage: %.2f V\n",summary->average_pack_voltage_v);
    (void)fprintf(stream, "Average temperature: %.2f C\n",summary->average_temperature_c);
    (void)fprintf(stream, "Maximum absolute current: %.2f A\n",summary->maximum_absolute_current_a);

}
