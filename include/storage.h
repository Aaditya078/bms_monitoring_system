#ifndef STORAGE_H
#define STORAGE_H

#include "bms.h"

#ifdef __cplusplus
extern "C" {
#endif

BmsError bms_save_to_file(const char *filename,const BmsReading records[], size_t count);
BmsError bms_load_from_file(const char *filename,BmsReading records[], size_t capacity,size_t *loaded_count);

#ifdef __cplusplus
}
#endif

#endif
