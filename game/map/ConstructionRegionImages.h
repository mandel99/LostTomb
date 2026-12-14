#pragma once

#include "map/SurfaceTiles.h"

/* Native extent starts at x-1,y-1 and clips to the logical map dimensions. */
void MapRefreshWallRegion(MapSurfaceContext *context,
    int32_t x,int32_t y,int32_t size); /* 0047AFD0 */
void MapRefreshRoadSquare(MapSurfaceContext *context,
    int32_t x,int32_t y,int32_t size); /* 0047B480 */
