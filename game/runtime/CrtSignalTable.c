#include "runtime/CrtSignalTable.h"

#include <stddef.h>

_Static_assert(sizeof(CrtSignalRecord) == 12 &&
               offsetof(CrtSignalRecord, signalNumber) == 4 &&
               offsetof(CrtSignalRecord, handler) == 8,
               "CRT signal record layout must match Pharaoh.exe");

/* Complete zero-callee C translation of Pharaoh.exe 0x00569DC7. */
CrtSignalRecord *CrtSignalRecordFind(
    CrtSignalRecord *records, uint32_t recordCount,
    int32_t signalNumber)
{
    CrtSignalRecord *record = records;
    CrtSignalRecord *end = records + recordCount;

    if (record->signalNumber != signalNumber) {
        do {
            ++record;
            if (record >= end)
                break;
        } while (record->signalNumber != signalNumber);
    }
    if (record >= end || record->signalNumber != signalNumber)
        return NULL;
    return record;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x005678F9. */
CrtSignalLookupRecord *CrtSignalLookupRecordFind(
    CrtSignalLookupRecord *records, uint32_t recordCount,
    int32_t key)
{
    CrtSignalLookupRecord *record = records;
    CrtSignalLookupRecord *end = records + recordCount;

    if (record->key != key) {
        do {
            ++record;
            if (record >= end)
                break;
        } while (record->key != key);
    }
    if (record >= end || record->key != key)
        return NULL;
    return record;
}
