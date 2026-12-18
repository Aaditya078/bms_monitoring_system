#ifndef REPORT_H
#define REPORT_H

#include <stdio.h>
#include "bms.h"

#ifdef __cplusplus
extern "C" {
#endif

BmsError bms_calculate_summary(const BmsReading records[], size_t count, BmsSummary *summary);
void bms_print_reading(FILE *stream, const BmsReading *reading);
void bms_print_summary(FILE *stream, const BmsSummary *summary);

#ifdef __cplusplus
}
#endif

#endif
