#ifndef STORAGE_H
#define STORAGE_H

#include "bms.h"

/* Allows these C functions to be called from C++ test files. */
#ifdef __cplusplus
extern "C" {
#endif

/* Saves all battery readings into a CSV file. */
BmsError bms_save_to_file(const char *filename,const BmsReading records[], size_t count);

/* Loads battery readings from a CSV file into the records array.
   loaded_count stores the number of successfully loaded readings. */
BmsError bms_load_from_file(const char *filename,BmsReading records[], size_t capacity,size_t *loaded_count);

#ifdef __cplusplus
}
#endif

#endif
