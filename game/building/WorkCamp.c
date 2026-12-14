/* Work camp walker spawning. */
#include "building/WorkCamp.h"
#include "walker/WalkerActionIds.h"

#include "core/PercentageScale.h"
#include "walker/WalkerStateIds.h"

enum {
    WalkerFloodplain = 5,
    WalkerLaborer = 0x55,
    MaxLaborers = 4
};

/* 0x00467220: keep one type-5 walker for a non-floodplain-farm building at the
   road-access result tile. Native restores that result after 0x004B1DF0. */
void WorkCampSpawnFloodplainWalker(WorkCampContext *c, int32_t buildingId)
{
    const int32_t x = c->roadAccess->resultX, y = c->roadAccess->resultY;
    BuildingTypeRecord *b = &c->buildings[buildingId];
    const int16_t walkerId = b->walkerId2;

    if (BuildingIsFloodplainFarm(c->industry, buildingId) != 0 ||
            c->players[*c->currentPlayer].native24 < 1) {
        return;
    }
    if (walkerId == 0) {
        const int32_t id = WalkerCreate(c->walkerCreate, b->player, WalkerFloodplain, x, y, 0);
        b->walkerId2 = (int16_t)id;
        c->walkers[id].actionState = 1;
        c->walkers[id].buildingId = (int16_t)buildingId;
        WalkerPatrolSetTarget(c->patrol, id);
        c->roadAccess->resultX = x;
        c->roadAccess->resultY = y;
        return;
    }
    if (c->walkers[walkerId].state == WalkerStateUnused) {
        b->walkerId2 = 0;
    }
    if (c->walkers[walkerId].type != WalkerFloodplain) {
        b->walkerId2 = 0;
    }
    if (c->walkers[walkerId].buildingId != buildingId) {
        b->walkerId2 = 0;
    }
}

/* 0x004BED70: spawn laborers at a rate set by the staffing percentage. */
void WorkCampSpawnLaborers(WorkCampContext *c, int32_t buildingId)
{
    BuildingTypeRecord *b = &c->buildings[buildingId];
    int32_t percent, delayLimit, x, y;

    if (b->housesCovered < 1) {
        b->nativeC3 = 2;
    }
    if (MapHasRoadAccess(c->roadAccess, b->x, b->y, b->size) == 0) {
        return;
    }
    if (b->housesCovered < 0x33) {
        WorkCampSpawnFloodplainWalker(c, buildingId);
    }
    x = c->roadAccess->resultX;
    y = c->roadAccess->resultY;
    percent = ScaleValueToPercent(b->numWorkers, c->models[b->buildingType].workers).value;
    if (percent >= 100) {
        delayLimit = 3;
    } else if (percent >= 75) {
        delayLimit = 7;
    } else if (percent >= 50) {
        delayLimit = 15;
    } else if (percent >= 25) {
        delayLimit = 29;
    } else if (percent >= 1) {
        delayLimit = 47;
    } else {
        return;
    }
    if (b->runtimeValueA6 >= MaxLaborers) {
        return;
    }
    if (++b->walkerSpawnDelay > delayLimit) {
        int32_t id;
        b->walkerSpawnDelay = 0;
        id = WalkerCreate(c->walkerCreate, b->player, WalkerLaborer, x, y, 0);
        b->walkerId = (int16_t)id;
        ++b->runtimeValueA6;
        c->walkers[id].actionState = LaborerActionIdle;
        c->walkers[id].buildingId = (int16_t)buildingId;
    }
}
