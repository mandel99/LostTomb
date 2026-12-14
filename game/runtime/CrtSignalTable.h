#pragma once

#include <stdint.h>

typedef struct CrtSignalRecord {
    uint32_t reserved;
    int32_t signalNumber;
    uint32_t handler;
} CrtSignalRecord;

typedef struct CrtSignalLookupRecord {
    int32_t key;
    uint32_t valueA;
    uint32_t valueB;
} CrtSignalLookupRecord;

CrtSignalRecord *CrtSignalRecordFind(
    CrtSignalRecord *records, uint32_t recordCount,
    int32_t signalNumber);
CrtSignalLookupRecord *CrtSignalLookupRecordFind(
    CrtSignalLookupRecord *records, uint32_t recordCount,
    int32_t key);
