#pragma once

#include "map/SurfaceTiles.h"
#include "rendering/ImageDraw.h"

typedef struct FarmTileDrawContext {
    MapSurfaceContext *surface;
    ImageDrawContext *draw;
    int32_t meadowFarmImageFirst;
    int32_t tileHalfWidth;
    int32_t tileHalfHeight;
    int32_t tileHeight;
    void *userData;
    int32_t (*hasWaterAccess)(void *userData, int32_t buildingId);
    const uint8_t *sprites;           /* 0x00ADC36C */
    int32_t floodplainFarmImageFirst;
    int32_t laborerWorkImageFirst;
    int32_t laborerGrownImageFirst;
    int32_t laborerHarvestImageFirst;
    int32_t farmMaxProgress;
    int32_t floodState;
    int32_t gameDay;
    int32_t gameTick;
    int32_t locustsCountdown;
    int32_t reedGathererImageFirst;
    int32_t cattleRanchImageFirst;
    const SpriteGroupRecord *groups; /* 0x00F55BB0, crop groups by farm kind */
    int32_t (*isOnFloodplain)(void *userData, int32_t buildingId);
    int32_t (*isNearWater)(void *userData, int32_t buildingId);
} FarmTileDrawContext;

void MapFarmTilesMeadow(const FarmTileDrawContext *context,
    int32_t buildingId, int32_t x, int32_t y, int32_t image,
    int32_t parts, uint8_t extra); /* 0x00488690 */
void MapFarmTilesFloodplain(
    const FarmTileDrawContext *context, int32_t buildingId,
    int32_t x, int32_t y, int32_t image, int32_t parts,
    uint8_t extra); /* 0x00488840 */
void MapDrawFarm(const FarmTileDrawContext *context,
    int32_t buildingId, int32_t x, int32_t y,
    uint8_t extra); /* 0x00488C20 */
