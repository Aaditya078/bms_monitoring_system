#ifndef REPORT_H
#define REPORT_H

#include <stdio.h>
#include "bms.h"

#ifdef __cplusplus        /* Allows these C functions to be called from C++ test files. */
extern "C" {
#endif

/* Calculates summary statistics from all battery readings. */
BmsError bms_calculate_summary(const BmsReading records[], size_t count, BmsSummary *summary);
/* Displays the details of an individual battery reading. */
void bms_print_reading(FILE *stream, const BmsReading *reading);
/* Displays the overall battery monitoring summary. */
void bms_print_summary(FILE *stream, const BmsSummary *summary);

#ifdef __cplusplus
}
#endif

#endif
