/* Recruiter spawns: tower sentries. */
#include "military/RecruiterSpawn.h"
#include "building/BuildingTypeIds.h"
#include "building/BuildingStateIds.h"
#include "walker/WalkerMotionIds.h"
#include "walker/WalkerStateIds.h"
#include "walker/WalkerTypeIds.h"

enum {   ActionGoingToTower = 0x0c };

int32_t RecruiterCreateTowerSentry(RecruiterSpawnContext *c,
    int32_t recruiterId)
{
    const BuildingTypeRecord *recruiter = &c->buildings[recruiterId];

    if (*c->soldiersAvailable <= 0) {
        return 0;
    }
    for (int32_t id = 1; id < *c->highestBuildingId; ++id) {
        BuildingTypeRecord *tower = &c->buildings[id];
        WalkerQueryRecord *w;
        int32_t walkerId;

        if (tower->state != BuildingStateInUse || tower->roadNetworkId != recruiter->roadNetworkId ||
                tower->buildingType != Tower || tower->numWorkers <= 0 ||
                tower->walkerId2 != 0) {
            continue;
        }
        walkerId = WalkerCreate(c->walkerCreate, recruiter->player,
            Sentry, *c->resultX, *c->resultY, WalkerDirectionTop);
        w = &c->walkers[walkerId];
        w->actionState = ActionGoingToTower;
        /* The native road query reports through the shared result globals. */
        c->roadAccess->resultX = *c->resultX;
        c->roadAccess->resultY = *c->resultY;
        if (MapHasRoadAccess(c->roadAccess, tower->x, tower->y, tower->size) == 0) {
            w->state = WalkerStateDead;
        }
        *c->resultX = c->roadAccess->resultX;
        *c->resultY = c->roadAccess->resultY;
        w->destinationX = (int16_t)*c->resultX;
        w->destinationY = (int16_t)*c->resultY;
        w->buildingId = (int16_t)id;
        tower->walkerId2 = (int16_t)walkerId;
        return 1;
    }
    return 0;
}
