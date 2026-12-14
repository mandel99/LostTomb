#pragma once
#include "map/SurfaceTiles.h"
#include "map/TerrainQueries.h"
#include "map/TileAdjacency.h"
#include "rendering/WaterLiftImage.h"

typedef struct MapSquareCell {
    int32_t gridOffset;
    uint8_t imageOffset;
} MapSquareCell;

typedef struct BuildingFootprintMap {
    uint32_t *terrain; /* 0x00AF598C */
    int16_t *buildingIds; /* 0x00B4E6FC */
    uint8_t *propertyFlags; /* 0x00B285CC */
    uint32_t *imageIds; /* 0x00B7482C */
    uint8_t *tileStates; /* 0x00B67D1C */
    int32_t origin; /* 0x00BCA2D8 */
    int32_t width; /* 0x00BCA2D0 */
    int32_t height; /* 0x00BCA2D4 */
    int32_t viewOrientation; /* 0x00E94E04 */
    int32_t *placementError; /* 0x00BC9734 */
    int32_t *cursorOffset; /* 0x00BC9768 */
    const MapSquareCell (*squareCells)[6]; /* 0x005CC8C0 */
} BuildingFootprintMap;

void MapBuildingTilesAddWaterSize2(
    BuildingFootprintMap *map, int16_t buildingId,
    int32_t x, int32_t y, uint32_t imageId);
void MapBuildingTilesAddWaterSize3(
    BuildingFootprintMap *map, int16_t buildingId,
    int32_t x, int32_t y, uint32_t imageId);
int32_t MapTerrain2x2IsFlooded(
    FloodTile *const *floodTiles, int32_t mapOrigin,
    int32_t x, int32_t y);
int32_t MapBuildingIsFlooded(
    FloodTile *const *floodTiles, int32_t mapOrigin,
    const BuildingTypeRecord *buildings, int32_t buildingId);
void MapUpdateWaterLiftImage(MapSurfaceContext *surface,
    BuildingFootprintMap *map, WaterLiftImageState *state,
    int32_t building);
void MapBindWaterFootprint(BuildingFootprintMap *map,
    MapSurfaceContext *surface);
/* Terrain 0x00AF598C, buildings 0x007999D8, offsets 0x005CD6C8 (0x00487E60). */
uint32_t MapWaterLiftHasIntake(const uint32_t *terrain,
    const BuildingTypeRecord *buildings,const int32_t offsets[8],
    int32_t building);

/* Inputs of the water-supply image refresh 0x00467310. */
typedef struct WaterSupplyImageContext {
    BuildingTypeRecord *buildings;
    const MapTerrainView *map;
    MapSurfaceContext *surface;
    const int8_t *desirability;     /* 0x00AC2D4C */
    const int32_t *imageBase;      /* 0x00F56644 */
} WaterSupplyImageContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void WaterSupplyUpdateImage(WaterSupplyImageContext *c,
    int32_t buildingId);                                                   /* 0x00467310 */
uint8_t MapCanalWithRoadImage(const uint32_t *tileImages,
    const int32_t *canalImageBase, const uint32_t *terrain,
    const int8_t *heightValues, int32_t offset);                           /* 0x0051C460 */
