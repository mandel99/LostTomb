#include "scenario/SavedHistory.h"

#include <stddef.h>

_Static_assert(sizeof(SavedHistory) == 820 &&
    offsetof(SavedHistory, values) == 20,
    "native history snapshot layout");
_Static_assert(sizeof(void *) != 4 || sizeof(DynamicQueueSlot) == 28,
    "native dynamic history stride");

void HistoryRelease(DynamicQueueHeader *h,
    const HistoryMemory *memory)
{
    if (h->items != NULL) {
        memory->release(memory->userData, h->items);
        h->items = NULL;
    }
    h->capacity = 0;
    h->tail = 0;
    h->count = 0;
    h->head = 1;
}

uint8_t HistoryReserve(DynamicQueueHeader *h,
    int32_t capacity, const HistoryMemory *memory)
{
    if (capacity <= h->capacity) return 1;
    HistoryRelease(h, memory);
    h->capacity = capacity;
    const uint32_t bytes = (uint32_t)capacity * 4u;
    h->items = memory->allocate(memory->userData, bytes);
    const uint32_t words = bytes >> 2;
    for (uint32_t i = 0; i < words; ++i) h->items[i] = 0;
    h->head = 1;
    h->tail = 0;
    h->count = 0;
    return 1;
}

void HistoryImport(DynamicQueueHeader *h,
    SavedHistory snapshot, const HistoryMemory *memory)
{
    (void)HistoryReserve(h, snapshot.capacity, memory);
    h->count = snapshot.count;
    /* The flag is one byte of the native object's first DWORD. */
    ((uint8_t *)&h->reserved00)[0] = snapshot.flag;
    h->head = snapshot.head;
    h->tail = snapshot.tail;
}

void HistoryExport(DynamicQueueHeader *h,
    SavedHistory *snapshot)
{
    if (h->capacity > 200) h->capacity = 200;
    (void)DynamicQueueWrapIndex(h, &h->head);
    (void)DynamicQueueWrapIndex(h, &h->tail);
    (void)DynamicQueueWrapIndex(h, &h->count);
    snapshot->count = h->count;
    snapshot->capacity = h->capacity;
    snapshot->head = h->head;
    snapshot->tail = h->tail;
    snapshot->flag = ((const uint8_t *)&h->reserved00)[0];
    if (h->items != NULL) {
        const uint32_t words = ((uint32_t)h->capacity * 4u) >> 2;
        for (uint32_t i = 0; i < words; ++i)
            snapshot->values[i] = h->items[i];
    } else {
        for (uint32_t i = 0; i < 200; ++i) snapshot->values[i] = 0;
    }
}

void SavedHistoriesTransfer(DynamicQueueSlot histories[10],
    SavedHistory snapshots[10], uint8_t load,
    const HistoryMemory *memory)
{
    for (uint32_t i = 0; i < 10; ++i) {
        if (load != 0)
            HistoryImport(&histories[i].queue, snapshots[i], memory);
        else HistoryExport(&histories[i].queue, &snapshots[i]);
    }
}
