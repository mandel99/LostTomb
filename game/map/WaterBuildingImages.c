#include "map/TerrainFlags.h"
#include "map/EdgeFlags.h"
#include "map/WaterBuildingImages.h"
#include "map/SurfaceQueries.h"
#include <stddef.h>
#include "building/BuildingStateIds.h"
#include "map/OrientationIds.h"

enum {
    /* Footprint byte (0x00B285CC): a 2x2 water building sets bit 0 and clears
       bits 1..4; a larger one sets bit 1 and clears bit 4 only. */
    FootprintSmall = 0x01u, FootprintLarge = 0x02u,
    FootprintSmallClearBits = 0x1eu, FootprintMarker = 0x10u,
    WaterSupplyDesirableLevel = 30,
    /* Canal image offsets: a second set of 48 follows the first. */
    CanalImageSetSize = 48,
    CanalRoadAxisA = 0x0f, CanalRoadAxisB = 0x10,
    CanalRoadAxisABuildable = 0x2a, CanalRoadAxisBBuildable = 0x2b,
    CanalRoadJunction = 0x24, CanalRoadNone = 1
};

_Static_assert(sizeof(MapSquareCell)==8,
    "native footprint matrix cell stride");

/* Complete native47CF00/47D1F0 and487DC0/487E30; existing clean C moved
 * from TerrainQueries.c, reused from prior BuildingFootprint C. */
static void MapBuildingTilesAddWater(BuildingFootprintMap *map,
    int32_t size, int16_t buildingId, int32_t x, int32_t y,
    uint32_t imageId)
{
    int32_t accessX, accessY, row;
    if (map->viewOrientation == OrientationTop) {
        accessX = 0;
        accessY = size - 1;
    } else if (map->viewOrientation == OrientationRight) {
        accessX = 0;
        accessY = 0;
    } else if (map->viewOrientation == OrientationBottom) {
        accessX = size - 1;
        accessY = 0;
    } else {
        accessX = size - 1;
        accessY = size - 1;
    }
    if (x < 0 || y < 0 || x + size - 1 >= map->width ||
        y + size - 1 >= map->height) {
        *map->placementError = 1;
        return;
    }
    *map->cursorOffset = map->origin + y * MapGridWidth + x;
    for (row = 0; row < size; ++row) {
        int32_t column;
        for (column = 0; column < size; ++column) {
            const MapSquareCell *cell = &map->squareCells[row][column];
            const int32_t tile = *map->cursorOffset + cell->gridOffset;
            const uint32_t oldTerrain = map->terrain[tile];
            map->terrain[tile] = oldTerrain | TerrainFlagBuilding;
            if ((oldTerrain & TerrainFlagWater) == 0)
                map->terrain[tile] = (oldTerrain & TerrainMaskKeptOnClear) | TerrainFlagBuilding;
            map->buildingIds[tile] = buildingId;
            if (size == 2)
                map->propertyFlags[tile] =
                    (map->propertyFlags[tile] & ~FootprintSmallClearBits) | FootprintSmall;
            else
                map->propertyFlags[tile] =
                    (map->propertyFlags[tile] & ~FootprintMarker) | FootprintLarge;
            map->imageIds[tile] = imageId;
            map->tileStates[tile] = cell->imageOffset;
            if (column == accessX && row == accessY)
                map->tileStates[tile] |= EdgeDrawTile;
        }
    }
}

void MapBuildingTilesAddWaterSize2(
    BuildingFootprintMap *map, int16_t buildingId,
    int32_t x, int32_t y, uint32_t imageId)
{
    MapBuildingTilesAddWater(map, 2, buildingId, x, y, imageId);
}

void MapBuildingTilesAddWaterSize3(
    BuildingFootprintMap *map, int16_t buildingId,
    int32_t x, int32_t y, uint32_t imageId)
{
    MapBuildingTilesAddWater(map, 3, buildingId, x, y, imageId);
}

int32_t MapTerrain2x2IsFlooded(
    FloodTile *const *floodTiles, int32_t mapOrigin,
    int32_t x, int32_t y)
{
    const int32_t tile = mapOrigin + y * MapGridWidth + x;
    const FloodTile *flood = floodTiles[tile];
    if (flood != 0 && flood->isFloodplain == 0) return 1;
    flood = floodTiles[tile + 1];
    if (flood != 0 && flood->isFloodplain == 0) return 1;
    flood = floodTiles[tile + MapGridWidth];
    if (flood != 0 && flood->isFloodplain == 0) return 1;
    flood = floodTiles[tile + MapGridWidth + 1];
    return flood != 0 && flood->isFloodplain == 0;
}

int32_t MapBuildingIsFlooded(
    FloodTile *const *floodTiles, int32_t mapOrigin,
    const BuildingRecord *buildings, int32_t buildingId)
{
    return MapTerrain2x2IsFlooded(floodTiles, mapOrigin,
        buildings[buildingId].x, buildings[buildingId].y);
}

/* Typed view of the existing shared footprint matrix and map storage. */
void MapBindWaterFootprint(BuildingFootprintMap *map,
    MapSurfaceContext *surface)
{
    *map=(BuildingFootprintMap){surface->map->terrain,surface->buildingIds,
        surface->propertyFlags,surface->imageIds,surface->edgeFlags,
        surface->map->origin,surface->map->width,surface->map->height,
        *surface->buildingOrientation,(int32_t *)(void *)surface->placementFailed,
        (int32_t *)(void *)surface->currentTile,
        (const MapSquareCell (*)[6])(const void *)surface->footprints};
}

/* Complete native00487EC0, reused prior BuildingFootprint C. */
void MapUpdateWaterLiftImage(MapSurfaceContext *surface,
    BuildingFootprintMap *map,WaterLiftImageState *state,
    int32_t building)
{
    state->usesVariant=(uint8_t)MapBuildingIsFlooded(
        surface->floodTiles,surface->map->origin,surface->buildings,building);
    state->variantHigh=(uint8_t)(surface->buildings[building].farmWaterAccess!=0);
    int32_t direction=(int32_t)((uint32_t)surface->buildings[building].orientation-
        (uint32_t)(*surface->orientation/2));
    if (direction<0) direction=(int32_t)((uint32_t)direction+4u);
    const uint8_t alternate=MapSweepHasPassed(*surface->sweepCountdown,
        *surface->sweepStart,surface->buildings[building].x);
    static const uint16_t primary[4]={547,537,536,535};
    for (uint32_t i=0;i<4;++i) {
        state->primaryImages[i]=(int32_t)surface->groups[primary[i]].firstImage;
        state->alternateImages[i]=(int32_t)surface->groups[730+i].firstImage;
    }
    const uint32_t image=(uint32_t)MapWaterLiftImage(state,direction,alternate);
    MapBindWaterFootprint(map,surface);
    MapBuildingTilesAddWaterSize2(map,(int16_t)building,
        surface->buildings[building].x,surface->buildings[building].y,image);
}

/* Complete native00487E60. Both intake deltas belong to the raw BYTE view. */
uint32_t MapWaterLiftHasIntake(const uint32_t *terrain,
    const BuildingRecord *buildings,const int32_t offsets[8],
    int32_t building)
{
    const BuildingRecord *const b=&buildings[building];
    const uint32_t orientation=b->orientation;
    const uint32_t tile=(uint32_t)b->gridOffset;
    if ((terrain[tile+(uint32_t)offsets[orientation]]&TerrainFlagWater)!=0) return 1;
    return (terrain[tile+(uint32_t)offsets[orientation+4u]]&TerrainFlagWater)!=0;
}

/* 0x00467310: a water supply has access when ground water (0x80) lies within
   its 2x2 square; staffed supplies with access redraw their image, offset by 2
   when the tile desirability is 30 or more. */
void WaterSupplyUpdateImage(WaterSupplyImageContext *c, int32_t buildingId)
{
    BuildingRecord *b = &c->buildings[buildingId];

    if (b->state != BuildingStateInUse) {
        return;
    }
    b->farmWaterAccess = (uint8_t)(MapTerrainAnyTileInSquareWith(c->map, b->x,
        b->y, 2, TerrainFlagGroundwater) != 0);
    if (b->numWorkers != 0 && b->farmWaterAccess != 0) {
        const uint32_t image = (uint32_t)*c->imageBase +
            (c->desirability[b->gridOffset] < WaterSupplyDesirableLevel ? 0u : 2u);
        MapPlaceSurfaceSquare(c->surface, (uint16_t)buildingId, b->x, b->y, 2, 2,
            image, TerrainFlagBuilding);
    }
}

/* 0x0051C460: canal-with-road image index for a canal tile. */
uint8_t MapCanalWithRoadImage(const uint32_t *tileImages,
    const int32_t *canalImageBase, const uint32_t *terrain,
    const int8_t *heightValues, int32_t offset)
{
    int32_t index = (int32_t)tileImages[offset] - *canalImageBase;

    if (index >= CanalImageSetSize) {
        index -= CanalImageSetSize;
    }
    switch (index) {
    case 0x00: case 0x07: case 0x09: case 0x0f: case 0x11: case 0x13:
    case 0x2a: case 0x2c: case 0x2e:
        return MapTileIsBuildableForEditorAt(terrain, heightValues, offset) != 0 ?
            CanalRoadAxisABuildable : CanalRoadAxisA;
    case 0x01: case 0x06: case 0x08: case 0x10: case 0x12: case 0x14:
    case 0x2b: case 0x2d: case 0x2f:
        return MapTileIsBuildableForEditorAt(terrain, heightValues, offset) != 0 ?
            CanalRoadAxisBBuildable : CanalRoadAxisB;
    case 0x15: case 0x1c: case 0x1e: case 0x24: case 0x26: case 0x28:
        return CanalRoadJunction;
    case 0x16: case 0x1b: case 0x1d: case 0x25: case 0x27: case 0x29:
        return CanalRoadAxisB;
    default:
        return CanalRoadNone;
    }
}
