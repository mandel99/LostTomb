/* Water lift propagation and well service refresh. */
#include "map/WaterLiftPropagation.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"

#include <stddef.h>

#include "building/TypeQueries.h"
#include "core/MemoryFill.h"
#include "building/BuildingStateIds.h"

static BuildingTypeRecord *Bld(const WaterLiftContext *c, int32_t id)
{
    return (BuildingTypeRecord *)(void *)c->buildings + id;
}

void WaterLiftPropagationRebuild(const WaterLiftContext *c,
    const WaterLiftOperations *o)
{
    int32_t limit;
    uint8_t changed;

    MemoryAndU32(c->terrain, 0xcb10, 0xfeffdfffu);
    o->resetWaterTiles(o->userData);
    MemoryFillBytes((uint32_t *)(void *)c->workList, 8000u, 0);
    *c->workCursor = 0;
    *c->workCount = 0;
    for (int32_t id = 1; id <= *c->highestBuilding; ++id) {
        BuildingTypeRecord *b = Bld(c, id);
        uint8_t before;
        if (b->state != BuildingStateInUse || b->buildingType != WaterLift) {
            continue;
        }
        c->workList[(*c->workCount)++] = (int16_t)id;
        before = b->waterAccessState;
        b->waterAccessState = *c->liftsDisabled == 0 && o->liftHasSource(o->userData, id) != 0 ? 2 : 0;
        if (b->waterAccessState != before) {
            o->liftStateChanged(o->userData, id);
        }
    }
    o->refreshFloods(o->userData);
    limit = *c->workCount;
    do {
        changed = 0;
        *c->workCursor = 0;
        if (limit < 1) {
            break;
        }
        do {
            const int32_t id = c->workList[(*c->workCursor)++];
            BuildingTypeRecord *b = Bld(c, id);
            if (b->waterAccessState == 2 && b->numWorkers > 0) {
                b->waterAccessState = 1;
                changed = 1;
                (void)o->waterOrientation(o->userData, b->x, b->y, 0, 1);
                *c->liftOrientation = b->industryOrientation;
                o->irrigateFrom(o->userData,
                    b->gridOffset + c->frontOffsets[*c->liftOrientation ^ 2]);
                o->irrigateFrom(o->userData,
                    b->gridOffset + c->backOffsets[*c->liftOrientation ^ 2]);
                limit = *c->workCount;
            }
        } while (*c->workCursor < limit);
    } while (changed);
    *c->workCursor = 0;
    for (int32_t index = 0; index < limit; index = *c->workCursor) {
        BuildingTypeRecord *b;
        *c->workCursor = index + 1;
        b = Bld(c, c->workList[index]);
        if (b->numWorkers > 0 && b->waterAccessState != 0) {
            o->markTerrain(o->userData, b->x, b->y, 2, 2, 0x1000000u);
            limit = *c->workCount;
        }
    }
    for (int32_t id = 1; id <= *c->highestBuilding; ++id) {
        BuildingTypeRecord *b = Bld(c, id);
        const int16_t type = b->buildingType;
        int32_t image;
        if (b->state != BuildingStateInUse || (type != Well && type != WaterSupply)) {
            continue;
        }
        image = type == Well ? *c->wellImage : *c->fountainImage;
        if (c->desirability[b->gridOffset] >= 30) {
            image += 2;
        }
        if (type == Well) {
            o->setBuildingImage(o->userData, (uint16_t)id, b->x, b->y, 1, 1, image, 8);
            o->markTerrain(o->userData, b->x, b->y, 1, 2, TerrainFlagWellAccess);
        } else {
            o->setBuildingImage(o->userData, (uint16_t)id, b->x, b->y, 2, 2, image, 8);
        }
        b->waterAccessState = 1;
    }
}
