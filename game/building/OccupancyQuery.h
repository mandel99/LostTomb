#pragma once

#include <stdint.h>

#include "building/TypeQueries.h"

struct FloodTile;

typedef struct OccupancyOffset {
    uint32_t offset;
    uint32_t unused;
} OccupancyOffset;

typedef struct OccupancyState {
    uint32_t gridOrigin;                     /* 0x00BCA2D8 */
    uint32_t *lastOrigin;                    /* 0x00BC9768, the scene's one scan cell */
    const OccupancyOffset *offsets;    /* 0x005CC8C0 */
    const uint32_t *terrain;                  /* 0x00AF598C */
    const struct FloodTile *const *objects;   /* 0x00D05720, flood tile per cell */
    const BuildingRecord *buildings; /* 0x007999D8 */
} OccupancyState;

uint32_t RegionHasBlockingTile(OccupancyState *state,
    int32_t x, int32_t y, int32_t width, int32_t height, uint32_t mask);
uint32_t RegionHasActiveOccupant(OccupancyState *state,
    int32_t x, int32_t y, int32_t width, int32_t height);
uint32_t BuildingRegionHasWater(
    OccupancyState *state, int32_t building);
uint32_t BuildingHasActiveOccupant(OccupancyState *state,
    int32_t building);
void FarmReduceFertility(OccupancyState *state,
    int32_t building, int32_t percent, uint8_t *soilFertility);
