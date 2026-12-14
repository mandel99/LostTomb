#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "map/TileAdjacency.h"

/* The native area scans leave their position in three globals. */
typedef struct MapAreaCursor {
    int32_t *x;      /* 0x00D3B4E4 */
    int32_t *y;      /* 0x00D3B4E0 */
    int32_t *offset; /* 0x00BC9768 */
} MapAreaCursor;
uint8_t MapSweepHasPassed(int32_t countdown,int32_t sweepStart,int32_t column);
int32_t MapRoadCanalCrossingImage(uint32_t unusedGridOffset,int32_t imageOffset);
bool MapPlazaSquareFits(const uint32_t *terrain,
    const uint8_t *propertyFlags, const uint32_t *imageIds,
    int32_t tile);
uint8_t MapLastTileIsBuildableForEditor(
    const uint32_t *terrain, const int8_t *heightValues, int32_t lastTile);
int32_t MapRoadCanalFloodplainImage(int32_t imageOffset);
int32_t MapTerrainExistsInAreaWith(
    const MapTerrainView *map, int32_t x, int32_t y,
    int32_t size, int32_t radius, uint32_t mask,
    MapAreaCursor *cursor);
int32_t MapTerrainAllInAreaAre(
    const MapTerrainView *map, int32_t x, int32_t y,
    int32_t size, int32_t radius, uint32_t mask,
    MapAreaCursor *cursor);

int32_t MapTerrainAnyTileInSquareWith(
    const MapTerrainView *map, int32_t x, int32_t y,
    int32_t size, uint32_t mask);
int32_t MapTerrainAnyTileInSquareWithout(
    const MapTerrainView *map, int32_t x, int32_t y,
    int32_t size, uint32_t mask);
int32_t MapTerrainRowHasTwo(
    const MapTerrainView *map, int32_t x, int32_t y, uint32_t mask);
int32_t MapTerrainColumnHasTwo(
    const MapTerrainView *map, int32_t x, int32_t y, uint32_t mask);
uint8_t MapSweepMatchesTile(
    int32_t countdown, int32_t sweepStart, int32_t tile);
int32_t MapFindFreeTerrain(const MapTerrainView *map,int32_t x,int32_t y,
    int32_t size,int32_t radius,int32_t excluded,MapAreaCursor *cursor);
