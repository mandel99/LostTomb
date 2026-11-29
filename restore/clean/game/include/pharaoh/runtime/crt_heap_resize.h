#ifndef PHARAOH_RUNTIME_CRT_HEAP_RESIZE_H
#define PHARAOH_RUNTIME_CRT_HEAP_RESIZE_H

#include <stdint.h>
#include <stddef.h>

typedef struct PharaohCrtSmallHeapRegion {
    uint32_t reserved_00;
    uint32_t reserved_04;
    uint32_t region_bitmap;
    uint32_t base;
    uint32_t reserved_10;
} PharaohCrtSmallHeapRegion;

/* Native 32-bit small-heap state prefix consumed by Pharaoh.exe 0x00565C70. */
typedef struct PharaohCrtSmallHeapState {
    uint32_t nonempty_bins_low;
    uint32_t nonempty_bins_high;
    uint32_t region_bitmap;
    uint32_t arena_base;
    uint32_t metadata_base;
} PharaohCrtSmallHeapState;

int32_t pharaoh_crt_small_heap_resize_in_place(
    PharaohCrtSmallHeapState *heap, void *payload, uint32_t requested_bytes);
const PharaohCrtSmallHeapRegion *pharaoh_crt_small_heap_find_region(
    const PharaohCrtSmallHeapRegion *regions, uint32_t region_count,
    uint32_t address);
size_t pharaoh_crt_heap_allocation_size(
    const PharaohCrtSmallHeapRegion *regions, uint32_t region_count,
    void *process_heap, const void *allocation);

#endif
