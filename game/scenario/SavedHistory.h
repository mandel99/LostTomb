#pragma once

#include "core/RingQueue.h"

typedef struct SavedHistory {
    int32_t count, capacity, head, tail;
    uint8_t flag, reserved11[3];
    int32_t values[200];
} SavedHistory;

typedef struct HistoryMemory {
    void *userData;
    void *(*allocate)(void *userData, uint32_t bytes);
    void (*release)(void *userData, void *allocation);
} HistoryMemory;

/* Native 004F6760, 004F6700, 004F67E0 and 004F6810. Import consumes the
 * snapshot by value in the EXE and restores metadata only, not values[]. */
void HistoryRelease(DynamicQueueHeader *history,
    const HistoryMemory *memory);
uint8_t HistoryReserve(DynamicQueueHeader *history,
    int32_t capacity, const HistoryMemory *memory);
void HistoryImport(DynamicQueueHeader *history,
    SavedHistory snapshot, const HistoryMemory *memory);
void HistoryExport(DynamicQueueHeader *history,
    SavedHistory *snapshot);
/* Native 004D0A40: ten histories, byte-sized load/save selector. */
void SavedHistoriesTransfer(DynamicQueueSlot histories[10],
    SavedHistory snapshots[10], uint8_t load,
    const HistoryMemory *memory);
