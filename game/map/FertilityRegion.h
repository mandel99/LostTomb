#pragma once
#include "simulation/FloodBuild.h"
#include "map/DesirabilityRebuild.h"
typedef struct FertilityRegionContext {
    const int32_t *width,*height,*origin,*rowSkip; /* 0x00BCA2D0/D4/D8/DC */
    uint32_t *cursor; /* 0x00BC9768 */
    FloodTile *const *floodTiles; /* 0x00D05720 */
    const uint32_t *terrain; /* 0x00AF598C */
    uint32_t *images; /* 0x00B7482C */
    uint8_t *fertility; /* 0x00A5D4CC */
    const uint32_t *imageBase; /* 0x00F56C64 */
    const double *floodScale; /* 0x0056F528 */
    const double *scoreScale; /* 0x0056F670 */
    const double *imageScale; /* 0x0056F668 */
    const double *finalScale; /* 0x0056F660 */
    const DesirabilityRingContext *rings;
    MapSurfaceContext *surface;
} FertilityRegionContext;
void MapFertilityRefreshRegion(const FertilityRegionContext *,int32_t,int32_t,int32_t,int32_t,uint8_t); /* 0x00488E90 */
void MapFertilityRefreshRegionCallback(void *,int32_t,int32_t,int32_t,int32_t,uint8_t);
