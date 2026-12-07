#ifndef PHARAOH_BUILDING_OCCUPANCY_QUERY_H
#define PHARAOH_BUILDING_OCCUPANCY_QUERY_H

#include <stdint.h>

#include "pharaoh/building/type_queries.h"

typedef struct PharaohOccupancyOffset {
    uint32_t offset;
    uint32_t unused;
} PharaohOccupancyOffset;

typedef struct PharaohOccupancyState {
    uint32_t grid_origin;                     /* 0x00BCA2D8 */
    uint32_t last_origin;                     /* 0x00BC9768 */
    const PharaohOccupancyOffset *offsets;    /* 0x005CC8C0 */
    const uint32_t *terrain;                  /* 0x00AF598C */
    const uint8_t *const *objects;            /* 0x00D05720 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
} PharaohOccupancyState;

uint32_t pharaoh_region_has_blocking_tile(PharaohOccupancyState *state,
    int32_t x, int32_t y, int32_t width, int32_t height, uint32_t mask);
uint32_t pharaoh_region_has_active_occupant(PharaohOccupancyState *state,
    int32_t x, int32_t y, int32_t width, int32_t height);
uint32_t pharaoh_building_region_has_terrain_4(
    PharaohOccupancyState *state, int32_t building);
uint32_t pharaoh_building_has_active_occupant(PharaohOccupancyState *state,
    int32_t building);
void pharaoh_farm_reduce_fertility(PharaohOccupancyState *state,
    int32_t building, int32_t percent, uint8_t *soil_fertility);

#endif
