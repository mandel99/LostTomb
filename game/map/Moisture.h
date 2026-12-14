#pragma once
#include "map/SurfaceTiles.h"
#include "core/X87Numeric.h"
uint8_t MapMoistureFloodObjectsAround(
    FloodTile *const *objects, int32_t tile);
uint8_t MapOppositePairHasMask(
    const uint32_t *terrain, int32_t offset, uint32_t mask);
uint32_t MapMoistureOrWet(const uint32_t *terrain,
    FloodTile *const *objects, const uint8_t *moisture, int32_t tile);
uint32_t MapMoistureNeighbourShade(const uint32_t *terrain,
    FloodTile *const *objects, const uint8_t *moisture,
    int32_t tile, int32_t offset);
int32_t MapNearestTerrainRing(MapSurfaceContext *c,int32_t x,int32_t y,uint32_t mask,int32_t radiusLimit);
int32_t MapFertilityAtDistance(int32_t distance,int32_t limit);
uint32_t MapAdjustMoistureNeighbors(MapSurfaceContext *c,uint32_t tile);
void MapRebuildFertility(MapSurfaceContext *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1);
uint8_t MapExtendFloodplain(MapSurfaceContext *c,int32_t x,int32_t y);
uint8_t MapRemoveBlockedFloodplain(MapSurfaceContext *c,int32_t x,int32_t y);
uint8_t MapTrimFloodplainSpurs(MapSurfaceContext *c,int32_t x,int32_t y);
void MapRefreshPaintedRegion(MapSurfaceContext *c,int32_t x,int32_t y,int32_t radius);
void MapNormalizeFloodplainRegion(MapSurfaceContext *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void MapNormalizeFloodplainAll(MapSurfaceContext *c);
void MapRevalidateWaterImages(MapSurfaceContext *c);
void MapSetDuneImage(MapSurfaceContext *c,int32_t x,int32_t y,int32_t set);
void MapRefreshDuneRegion(MapSurfaceContext *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1);
