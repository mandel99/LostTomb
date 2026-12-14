#pragma once
#include <stdint.h>
#include "walker/RecordQueries.h"
#include "map/RouteTargetsAndPaths.h"
typedef struct TerrainTargetSearch {
    uint8_t *available40000; /* 0x00978D9A */
    uint8_t *availableOther; /* 0x00978D98 */
    const int32_t *rowLeft; /* 0x00BC9F24 */
    const int32_t *rowRight; /* 0x00BC9B94 */
    const uint32_t *rowStart; /* 0x00BC9804 */
    const int32_t *origin; /* 0x00BCA2D8 */
    const int32_t *mapWidth; /* 0x00BCA2D0 */
    const int32_t *mapHeight; /* 0x00BCA2D4 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int16_t *walkerIds; /* 0x00B350DC */
    const WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const uint8_t *nativeTileBytes; /* 0x00A43EAC */
    int32_t *candidates; /* 0x0096E6B4; 3999 entries */
    int32_t *resultX; /* 0x00D3B4E4 */
    int32_t *resultY; /* 0x00D3B4E0 */
    const AnimalRoutingContext *routing;
} TerrainTargetSearch;
/* 0x00486810 */
uint32_t MapFindTerrainTargetRegion(const TerrainTargetSearch *c,int32_t x,int32_t y,uint32_t reserved,uint32_t mask,int32_t minX,int32_t minY,int32_t maxX,int32_t maxY);
/* 0x004867E0 */
uint32_t MapFindTerrainTarget(const TerrainTargetSearch *c,int32_t x,int32_t y,uint32_t reserved,uint32_t mask);
