#include "runtime/SoundFileTable.h"

#include <string.h>

SoundNameEntry *SoundNameEntryConstruct(
    SoundNameEntry *entry)
{
    entry->buffer = NULL;
    entry->ownsBuffer = 0u;
    return entry;
}

void SoundNameEntryDestroy(SoundNameEntry *entry,
    const SoundFileMemoryOperations *memory)
{
    if (entry->ownsBuffer != 0u && entry->buffer != NULL) {
        memory->releaseBuffer(memory->userData, entry->buffer);
        entry->buffer = NULL;
    }
}

SoundFileTable *SoundFileTableConstruct(
    SoundFileTable *table, uint32_t *liveTableBytes)
{
    *liveTableBytes += 12u;
    table->entries = NULL;
    table->count = 0;
    table->capacity = 0;
    return table;
}

void SoundFileTableDestroy(SoundFileTable *table,
    uint32_t *liveTableBytes,
    const SoundFileMemoryOperations *memory)
{
    *liveTableBytes -= 12u;
    SoundFileTableClear(table, memory);
}

void SoundFileTableClear(SoundFileTable *table,
    const SoundFileMemoryOperations *memory)
{
    if (table->entries != NULL) {
        SoundNameEntry *const entries = table->entries;
        if (entries != NULL)
            (void)memory->deleteEntries(memory->userData, entries, 3u);
        table->entries = NULL;
    }
}

/* The native new[] block holds the entry count before the entries; the
   count is stored before the entries are constructed. */
int32_t SoundFileTableResize(SoundFileTable *table,
    int32_t requestedCapacity,
    const SoundFileMemoryOperations *memory)
{
    uint32_t *block;

    if (requestedCapacity < 1) {
        return 0;
    }

    SoundFileTableClear(table, memory);
    block = (uint32_t *)memory->allocate(memory->userData,
        (uint32_t)requestedCapacity * (uint32_t)sizeof(SoundNameEntry) +
        (uint32_t)sizeof(uint32_t));
    if (block != NULL) {
        block[0] = (uint32_t)requestedCapacity;
        memory->constructEntries(memory->userData,
            (SoundNameEntry *)(block + 1), requestedCapacity);
        table->entries = (SoundNameEntry *)(block + 1);
    } else {
        table->entries = NULL;
    }
    if (table->entries == NULL) {
        return 0;
    }

    table->capacity = requestedCapacity;
    table->count = 0;
    return 1;
}

int32_t SoundFileTableAdd(SoundFileTable *table,
    const char *path, int32_t copyString,
    const SoundFileMemoryOperations *memory)
{
    int32_t slot = table->count;
    int32_t index;
    SoundNameEntry *entry;

    if (table->count >= table->capacity) {
        return -1;
    }

    if (table->entries == NULL) {
        return -1;
    }

    for (index = 0; index < table->count; ++index) {
        entry = &table->entries[index];
        if (entry->buffer != NULL &&
            strcmp((const char *)entry->buffer, path) == 0) {
            return index;
        }
    }

    entry = &table->entries[slot];
    if (copyString == 0) {
        entry->buffer = (void *)path;
    } else {
        entry->buffer = memory->duplicateString(memory->userData, path);
    }
    entry->ownsBuffer = (uint32_t)copyString;
    table->count = slot + 1;
    return slot;
}
