#ifndef PHARAOH_MAP_DESIRABILITY_RINGS_H
#define PHARAOH_MAP_DESIRABILITY_RINGS_H

#include <stdint.h>

#include "pharaoh/map/ring_types.h"

typedef struct PharaohDesirabilityRingContext {
    const PharaohRingOffsetTables *rings;      /* 0x0070BAAC */
    const int16_t *distance_grid_offsets;      /* 0x0070C8EC, size-1 rings */
    int8_t *desirability;                      /* 0x00AC2D4C */
    int32_t *mark_cursor;                      /* 0x00BC9768 */
    const int32_t *grid_start;                 /* 0x00BCA2D8 */
    const int32_t *map_width, *map_height;     /* 0x00BCA2D0/0x00BCA2D4 */
} PharaohDesirabilityRingContext;

/* Complete typed C translation of Pharaoh.exe 0x004818A0: add `value` to the
   ring at `distance` around a size 1..6 footprint, clamped to -100..100.
   Near the map edge the native clamps the cursor cell, not the ring tile. */
void pharaoh_map_desirability_add_at_distance(const PharaohDesirabilityRingContext *c,
    int32_t x, int32_t y, int32_t size, int32_t distance, int8_t value);

#endif
