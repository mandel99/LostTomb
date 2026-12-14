#pragma once

#include <stddef.h>
#include <stdint.h>

typedef struct SoundNameEntry {
    void *buffer;
    uint32_t ownsBuffer;
} SoundNameEntry;

/* The entries come from a native new[] block: the entry count DWORD sits
   just before the first entry, and the table keeps the entry pointer. */
typedef struct SoundFileTable {
    int32_t capacity;
    int32_t count;
    SoundNameEntry *entries;
} SoundFileTable;

typedef struct SoundFileMemoryOperations {
    void *userData;
    void *(*allocate)(void *userData, uint32_t bytes);                    /* 0x00561A1D */
    /* __ehvec_ctor with the entry constructor 0x00560280 and destructor
       0x005602B0. */
    void (*constructEntries)(void *userData, SoundNameEntry *entries,
        int32_t count);                                                    /* 0x00561441 */
    SoundNameEntry *(*deleteEntries)(void *userData,
        SoundNameEntry *entries, uint32_t flags);                   /* 0x00560210 */
    void (*releaseBuffer)(void *userData, void *buffer);  /* 0x00561BDC */
    char *(*duplicateString)(void *userData, const char *string); /* 0x005631B0 */
} SoundFileMemoryOperations;

/* Original address 0x00560280. */
SoundNameEntry *SoundNameEntryConstruct(
    SoundNameEntry *entry);

/* Original address 0x005602B0. */
void SoundNameEntryDestroy(SoundNameEntry *entry,
    const SoundFileMemoryOperations *memory);

/* Original address 0x0055DBC0. liveTableBytes models the native shared
   sound-table allocation counter passed in from application state. */
SoundFileTable *SoundFileTableConstruct(
    SoundFileTable *table, uint32_t *liveTableBytes);

/* Original address 0x0055DBF8. */
void SoundFileTableDestroy(SoundFileTable *table,
    uint32_t *liveTableBytes,
    const SoundFileMemoryOperations *memory);

/* Original address 0x0055DC18. */
void SoundFileTableClear(SoundFileTable *table,
    const SoundFileMemoryOperations *memory);

/* Original address 0x0055DC63. */
int32_t SoundFileTableResize(SoundFileTable *table,
    int32_t requestedCapacity,
    const SoundFileMemoryOperations *memory);

/* Original address 0x0055DD3F. Returns an existing matching slot or appends
   the path. copyString is retained in the entry ownership field verbatim. */
int32_t SoundFileTableAdd(SoundFileTable *table,
    const char *path, int32_t copyString,
    const SoundFileMemoryOperations *memory);
