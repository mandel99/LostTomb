#ifndef PHARAOH_MAP_TERRAIN_TARGET_SEARCH_H
#define PHARAOH_MAP_TERRAIN_TARGET_SEARCH_H
#include <stdint.h>
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/map/route_targets_and_paths.h"
typedef struct PharaohTerrainTargetSearch {
    uint8_t *available_40000; /* 0x00978D9A */
    uint8_t *available_other; /* 0x00978D98 */
    const int32_t *row_left; /* 0x00BC9F24 */
    const int32_t *row_right; /* 0x00BC9B94 */
    const uint32_t *row_start; /* 0x00BC9804 */
    const int32_t *origin; /* 0x00BCA2D8 */
    const int32_t *map_width; /* 0x00BCA2D0 */
    const int32_t *map_height; /* 0x00BCA2D4 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int16_t *walker_ids; /* 0x00B350DC */
    const PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const uint8_t *native_tile_bytes; /* 0x00A43EAC */
    int32_t *candidates; /* 0x0096E6B4; 3999 entries */
    int32_t *result_x; /* 0x00D3B4E4 */
    int32_t *result_y; /* 0x00D3B4E0 */
    const PharaohAnimalRoutingContext *routing;
} PharaohTerrainTargetSearch;
/* 0x00486810 */
uint32_t pharaoh_map_find_terrain_target_region(const PharaohTerrainTargetSearch *c,int32_t x,int32_t y,uint32_t reserved,uint32_t mask,int32_t min_x,int32_t min_y,int32_t max_x,int32_t max_y);
/* 0x004867E0 */
uint32_t pharaoh_map_find_terrain_target(const PharaohTerrainTargetSearch *c,int32_t x,int32_t y,uint32_t reserved,uint32_t mask);
#endif
