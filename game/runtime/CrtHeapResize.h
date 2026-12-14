#pragma once

#include <stdint.h>
#include <stddef.h>

typedef struct CrtSmallHeapRegion {
    uint32_t reserved00;
    uint32_t reserved04;
    uint32_t regionBitmap;
    uint32_t base;
    uint32_t reserved10;
} CrtSmallHeapRegion;

/* Native 32-bit small-heap state prefix consumed by Pharaoh.exe 0x00565C70. */
typedef struct CrtSmallHeapState {
    uint32_t nonemptyBinsLow;
    uint32_t nonemptyBinsHigh;
    uint32_t regionBitmap;
    uint32_t arenaBase;
    uint32_t metadataBase;
} CrtSmallHeapState;

int32_t CrtSmallHeapResizeInPlace(
    CrtSmallHeapState *heap, void *payload, uint32_t requestedBytes);
const CrtSmallHeapRegion *CrtSmallHeapFindRegion(
    const CrtSmallHeapRegion *regions, uint32_t regionCount,
    uint32_t address);
size_t CrtHeapAllocationSize(
    const CrtSmallHeapRegion *regions, uint32_t regionCount,
    void *processHeap, const void *allocation);
