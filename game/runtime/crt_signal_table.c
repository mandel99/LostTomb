#include "pharaoh/runtime/crt_signal_table.h"

#include <stddef.h>

_Static_assert(sizeof(PharaohCrtSignalRecord) == 12 &&
               offsetof(PharaohCrtSignalRecord, signal_number) == 4 &&
               offsetof(PharaohCrtSignalRecord, handler) == 8,
               "CRT signal record layout must match Pharaoh.exe");

/* Complete zero-callee C translation of Pharaoh.exe 0x00569DC7. */
PharaohCrtSignalRecord *pharaoh_crt_signal_record_find(
    PharaohCrtSignalRecord *records, uint32_t record_count,
    int32_t signal_number)
{
    PharaohCrtSignalRecord *record = records;
    PharaohCrtSignalRecord *end = records + record_count;

    if (record->signal_number != signal_number) {
        do {
            ++record;
            if (record >= end)
                break;
        } while (record->signal_number != signal_number);
    }
    if (record >= end || record->signal_number != signal_number)
        return NULL;
    return record;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x005678F9. */
PharaohCrtSignalLookupRecord *pharaoh_crt_signal_lookup_record_find(
    PharaohCrtSignalLookupRecord *records, uint32_t record_count,
    int32_t key)
{
    PharaohCrtSignalLookupRecord *record = records;
    PharaohCrtSignalLookupRecord *end = records + record_count;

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
