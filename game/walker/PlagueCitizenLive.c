#include "walker/PlagueCitizenLive.h"
#include <stddef.h>
#include "walker/TerrainUsageIds.h"
#include "walker/WalkerStateIds.h"
_Static_assert(sizeof(WalkerQueryRecord)==0x184 && offsetof(WalkerQueryRecord,maxRoamLength)==0x42 &&
    offsetof(WalkerQueryRecord,crossCountryX)==0x4a && offsetof(WalkerQueryRecord,buildingId)==0x5a &&
    offsetof(WalkerQueryRecord,isGhost)==0x65 && offsetof(WalkerQueryRecord,terrainUsage)==0x72 &&
    offsetof(WalkerQueryRecord,cartImageId)==0x180,"plague citizen walker fields");

enum { PlagueCitizenCreated = 8, PlagueCitizenGoingToRoad = 9, PlagueCitizenRoaming = 10,
    PlagueCitizenCorpse = 4, PlagueCitizenFrames = 12, PlagueCitizenRoadRadius = 2, };

static int32_t PlagueHomeHasRoad(const PlagueCitizenLive *c, int32_t home)
{
    const BuildingTypeRecord *b = &c->buildings[home];
    return c->roadWithin(c->userData, b->x, b->y, b->size, PlagueCitizenRoadRadius);
}

void WalkerPlagueCitizenActionLive(const PlagueCitizenLive *c)
{
    WalkerQueryRecord *w = &c->walkers[*c->currentWalker];
    int32_t home, direction;
    w->cartImageId = *c->shadowImage;
    w->terrainUsage = TerrainUsageRoads;
    w->useCrossCountry = 0;
    w->maxRoamLength = w->waitTicks;
    home = w->buildingId;
    if (++w->animationFrame >= PlagueCitizenFrames) w->animationFrame = 0;
    w->isGhost = 0;
    if (w->actionState == PlagueCitizenCreated) {
        w->isGhost = 1;
        w->animationFrame = 0;
        if (!PlagueHomeHasRoad(c, home)) {
            c->walkers[*c->currentWalker].state = WalkerStateDead;
        } else {
            int32_t id = *c->currentWalker;
            w = &c->walkers[id];
            w->actionState = PlagueCitizenGoingToRoad;
            w->destinationX = (int16_t)*c->resultX;
            w->destinationY = (int16_t)*c->resultY;
            c->setCrossCountry(c->userData, id, w->crossCountryX, w->crossCountryY,
                w->destinationX * 15, w->destinationY * 15, 0);
            c->walkers[*c->currentWalker].roamLength = 0;
        }
    } else if (w->actionState == PlagueCitizenGoingToRoad) {
        w->useCrossCountry = 1;
        w->isGhost = 1;
        if (c->moveCrossCountry(c->userData, *c->currentWalker, 1) == 1) {
            int32_t id = *c->currentWalker;
            w = &c->walkers[id];
            if (c->buildingGrid[w->gridOffset] == home) {
                w->state = WalkerStateDead;
            } else {
                w->actionState = PlagueCitizenRoaming;
                c->initRoaming(c->userData, id);
                c->walkers[*c->currentWalker].roamLength = 0;
            }
        }
    } else if (w->actionState == PlagueCitizenRoaming) {
        w->isGhost = 0;
        ++w->roamLength;
        if (w->roamLength >= w->maxRoamLength) {
            if (PlagueHomeHasRoad(c, home)) {
                c->walkers[*c->currentWalker].state = WalkerStateDead;
                return;
            }
            c->walkers[*c->currentWalker].state = WalkerStateDead;
        }
        c->roamTicks(c->userData, *c->currentWalker, 1);
    }
    w = &c->walkers[*c->currentWalker];
    direction = (int8_t)w->direction;
    if (direction >= 8) direction = (int8_t)w->previousDirection;
    direction -= *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) *c->imageDirection = direction + 8;
    if (w->actionState == PlagueCitizenCorpse) {
        w->imageId = *c->deathImage + c->corpseOffsets[w->waitTicks / 2];
        return;
    }
    w->imageId = *c->citizenImage + w->animationFrame * 8 + *c->imageDirection;
}
