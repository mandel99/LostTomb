#include "assets/ImageGroups.h"
#include "map/TerrainFlags.h"
#include "map/FarmTiles.h"
#include "building/BuildingTypeIds.h"
#include "simulation/FloodStateIds.h"
#include "map/OrientationIds.h"

static int32_t AddI32(int32_t a, int32_t b)
{ return (int32_t)((uint32_t)a + (uint32_t)b); }

/* Complete one-callback C translation of Pharaoh.exe 0x00488690. */
void MapFarmTilesMeadow(const FarmTileDrawContext *c,
    int32_t buildingId, int32_t x, int32_t y, int32_t image,
    int32_t parts, uint8_t extra)
{
    static const int32_t meadowX[5] = {-2,-1,0,1,2};
    static const int32_t meadowY[5] = {0,1,2,1,0};
    static const int32_t order[5] = {0,4,1,3,2};
    int32_t crops[5];
    int32_t step;

    if (extra == 0) {
        int32_t dry = c->hasWaterAccess(c->userData, buildingId) == 0;
        MapPlaceSurfaceSquare(c->surface, (uint16_t)buildingId,
            x, y, 3, 3, (uint32_t)(c->meadowFarmImageFirst + dry), TerrainFlagBuilding);
        return;
    }
    step = parts / 10;
    for (int32_t i = 0; i < 5; ++i) {
        crops[i] = image + (step < 4 ? step : 5);
        step -= 4;
        if (step < 0) step = 0;
    }
    for (int32_t i = 0; i < 5; ++i) {
        int32_t part = order[i];
        const SpriteImageRecordContext *record = SpriteImageRecord(
            c->draw->images, *c->draw->imageCount, crops[part]);
        int32_t px = AddI32(x, meadowX[part] * c->tileHalfWidth);
        int32_t py = AddI32(y, meadowY[part] * c->tileHalfHeight);
        py = AddI32(py, c->tileHeight * 2 - record->height);
        ImageDraw(c->draw, (uint32_t)crops[part],
            (uint32_t)px, (uint32_t)py);
    }
}

static int32_t FloodFarmTile(const FarmTileDrawContext *c,
    const BuildingRecord *building)
{
    const int32_t base = c->surface->map->origin + building->x +
        building->y * 228;
    const int32_t size = building->size;
    switch (*c->surface->orientation) {
    /* Native corner tables 0x005CC890/0x005CC8C0/0x005CC8B8/0x005CC888. */
    case OrientationTop: return base + (size - 1) * 228;
    case OrientationRight: return base;
    case OrientationBottom: return base + size - 1;
    case OrientationLeft: return base + (size - 1) * 229;
    default: return 0;
    }
}

static int32_t FarmFertilityAverage(const FarmTileDrawContext *c,
    int32_t x, int32_t y)
{
    const int32_t origin = c->surface->map->origin + y * 228 + x;
    double divisor = 0.0;
    int32_t sum = 0;
    *c->surface->currentTile = (uint32_t)origin;
    for (int32_t row = 0; row < 3; ++row) {
        for (int32_t column = 0; column < 3; ++column) {
            const uint32_t tile = (uint32_t)origin +
                c->surface->footprints[row][column].gridOffset;
            divisor += 1.0;
            sum += (int32_t)c->surface->fertility[tile] + 1;
        }
    }
    return (int32_t)((double)sum / divisor) + 1;
}

/* Complete typed C translation of Pharaoh.exe 0x00488840. */
void MapFarmTilesFloodplain(const FarmTileDrawContext *c,
    int32_t buildingId, int32_t x, int32_t y, int32_t image,
    int32_t parts, uint8_t extra)
{
    static const int32_t floodX[9] = {0,1,2,-1,0,1,-2,-1,0};
    static const int32_t floodY[9] = {-2,-1,0,-1,0,1,0,1,2};
    const BuildingRecord *building =
        &c->surface->buildings[buildingId];
    int32_t tile, sprite, scaled, kind = 0, slot = -1, step;

    if (extra == 0) {
        const int32_t fertility = FarmFertilityAverage(c, x, y);
        MapPlaceSurfaceSquare(c->surface, (uint16_t)buildingId,
            x, y, 3, 3,
            (uint32_t)(fertility / 14 + c->floodplainFarmImageFirst), TerrainFlagBuilding);
        return;
    }
    tile = FloodFarmTile(c, building);
    sprite = c->sprites[tile];
    scaled = 10 * parts;
    if (sprite != 0 && building->numWorkers > 0) {
        if (scaled < c->farmMaxProgress / 5) {
            kind = 1;
            slot = 4;
        } else if (c->floodState == FloodStateImminent) {
            kind = 3;
            slot = c->surface->random[tile + c->gameDay] % 7;
        } else {
            kind = 2;
            slot = (int32_t)(((double)scaled /
                (double)(c->farmMaxProgress + 1)) * 9.0);
        }
    }
    step = parts / 10;
    for (int32_t i = 0; i < 9; ++i) {
        const int32_t crop = image + (step < 5 ? step : 5);
        const SpriteImageRecordContext *record = SpriteImageRecord(
            c->draw->images, *c->draw->imageCount, crop);
        int32_t px = AddI32(x, floodX[i] * c->tileHalfWidth);
        int32_t py = AddI32(y, floodY[i] * c->tileHalfHeight);
        py = AddI32(py, c->tileHeight * 2 - record->height);
        ImageDraw(c->draw, (uint32_t)crop, (uint32_t)px,
            (uint32_t)py);
        step -= 2;
        if (step < 0) step = 0;
        if (kind != 0 && slot == i && c->locustsCountdown < 1) {
            int32_t frame, base, worker, workerX, workerY;
            if (kind == 1) {
                frame = ((c->gameTick >> 3) + buildingId) & 7;
                base = c->laborerGrownImageFirst;
            } else if (kind == 2) {
                frame = (c->surface->random[tile] + i) % 7;
                base = c->laborerWorkImageFirst;
            } else {
                frame = c->surface->random[tile] % 7;
                base = c->laborerHarvestImageFirst;
            }
            worker = base + frame + sprite * 8 - 8;
            record = SpriteImageRecord(c->draw->images,
                *c->draw->imageCount, worker);
            workerX = px + c->tileHalfWidth - record->spriteOffsetX;
            workerY = py + c->tileHalfHeight * 3 -
                record->spriteOffsetY - 5;
            ImageDraw(c->draw, (uint32_t)worker,
                (uint32_t)workerX, (uint32_t)workerY);
        }
    }
}

static int32_t FarmCropIndex(int32_t type)
{
    switch (type) {
    case BarleyFarm: return 0;
    case FlaxFarm: return 1;
    case GrainFarm: return 2;
    case LettuceFarm: return 3;
    case PomegranatesFarm: return 4;
    case ChickpeasFarm: return 5;
    case ReedGatherer: return 8;
    case FigFarm: return 7;
    case HennaFarm: return 9;
    default: return -1;
    }
}

/* Complete typed C translation of Pharaoh.exe 0x00488C20. */
void MapDrawFarm(const FarmTileDrawContext *c,
    int32_t buildingId, int32_t x, int32_t y, uint8_t extra)
{
    const BuildingRecord *building =
        &c->surface->buildings[buildingId];
    const int32_t type = building->buildingType;
    int32_t crop;

    if (type == ReedGatherer) {
        MapPlaceSurfaceSquare(c->surface, (uint16_t)buildingId,
            x, y, 2, 2, (uint32_t)c->reedGathererImageFirst, TerrainFlagBuilding);
        return;
    }
    if (type == CattleRanch) {
        MapPlaceSurfaceSquare(c->surface, (uint16_t)buildingId,
            x, y, 3, 3, (uint32_t)c->cattleRanchImageFirst, TerrainFlagBuilding);
        return;
    }
    crop = FarmCropIndex(type);
    if (crop < 0) return;
    /* The native builds this group table on its stack (0x00488C20). */
    static const uint16_t cropGroups[10] = {ImageGroupBarleyCrops,ImageGroupFlaxCrops,
        ImageGroupGrainCrops,ImageGroupLettuceCrops,ImageGroupPomegranateCrops,
        ImageGroupChickpeaCrops,ImageGroupFigCrops,ImageGroupFigCrops,ImageGroupFigCrops,
        ImageGroupHennaCrops};
    const int32_t image = (int32_t)c->groups[cropGroups[crop]].firstImage;
    const int32_t parts = building->farmProgress / 10;
    if (c->isOnFloodplain(c->userData, buildingId) == 0) {
        MapFarmTilesMeadow(c, buildingId, x, y,
            image, parts, extra);
    } else if (c->isNearWater(c->userData, buildingId) == 0) {
        MapFarmTilesFloodplain(c, buildingId, x, y,
            image, parts, extra);
    }
}
