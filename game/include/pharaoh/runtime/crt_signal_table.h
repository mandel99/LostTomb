#ifndef PHARAOH_RUNTIME_CRT_SIGNAL_TABLE_H
#define PHARAOH_RUNTIME_CRT_SIGNAL_TABLE_H

#include <stdint.h>

typedef struct PharaohCrtSignalRecord {
    uint32_t reserved;
    int32_t signal_number;
    uint32_t handler;
} PharaohCrtSignalRecord;

typedef struct PharaohCrtSignalLookupRecord {
    int32_t key;
    uint32_t value_a;
    uint32_t value_b;
} PharaohCrtSignalLookupRecord;

PharaohCrtSignalRecord *pharaoh_crt_signal_record_find(
    PharaohCrtSignalRecord *records, uint32_t record_count,
    int32_t signal_number);
PharaohCrtSignalLookupRecord *pharaoh_crt_signal_lookup_record_find(
    PharaohCrtSignalLookupRecord *records, uint32_t record_count,
    int32_t key);

#endif
