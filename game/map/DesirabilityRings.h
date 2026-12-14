#pragma once

#include <stdint.h>

#include "map/RingTypes.h"

typedef struct DesirabilityRingContext {
    const RingOffsetTables *rings;      /* 0x0070BAAC */
    const int16_t *distanceGridOffsets;      /* 0x0070C8EC, size-1 rings */
    int8_t *desirability;                      /* 0x00AC2D4C */
    int32_t *markCursor;                      /* 0x00BC9768 */
    const int32_t *gridStart;                 /* 0x00BCA2D8 */
    const int32_t *mapWidth, *mapHeight;     /* 0x00BCA2D0/0x00BCA2D4 */
} DesirabilityRingContext;

/* Complete typed C translation of Pharaoh.exe 0x004818A0: add `value` to the
   ring at `distance` around a size 1..6 footprint, clamped to -100..100.
   Near the map edge the native clamps the cursor cell, not the ring tile. */
void MapDesirabilityAddAtDistance(const DesirabilityRingContext *c,
    int32_t x, int32_t y, int32_t size, int32_t distance, int8_t value);
