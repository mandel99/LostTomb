#include "walker/NobleLive.h"
#include <stddef.h>
#include "building/BuildingStateIds.h"
#include "walker/TerrainUsageIds.h"
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(WalkerQueryRecord,animationFrame)==0x01 &&
    offsetof(WalkerQueryRecord,useCrossCountry)==0x0C &&
    offsetof(WalkerQueryRecord,direction)==0x11 &&
    offsetof(WalkerQueryRecord,waitTicks)==0x36 &&
    offsetof(WalkerQueryRecord,actionState)==0x38 &&
    offsetof(WalkerQueryRecord,maxRoamLength)==0x42 &&
    offsetof(WalkerQueryRecord,buildingId)==0x5A &&
    offsetof(WalkerQueryRecord,terrainUsage)==0x72, "noble walker fields");

enum {  RoamLength = 128,  
    AnimationFrames = 12, ActionDying = 4, Directions = 8 };

void WalkerNobleActionLive(const NobleLive *c)
{
    int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = &c->walkers[id];
    int32_t direction;
    w->terrainUsage = TerrainUsageRoads;
    w->useCrossCountry = 0;
    w->maxRoamLength = RoamLength;
    if (c->buildings[w->buildingId].state != BuildingStateInUse) w->state = WalkerStateDead;
    w->animationFrame = (uint8_t)(w->animationFrame + 1);
    if (w->animationFrame >= AnimationFrames) w->animationFrame = 0;
    c->roam(c->userData);
    w = &c->walkers[*c->currentWalker];
    direction = (int8_t)w->direction - *c->orientation;
    if (direction < 0) direction += Directions;
    *c->imageDirection = direction;
    if (w->actionState == ActionDying)
        w->imageId = c->corpseOffsets[w->waitTicks / 2] + *c->corpseImage;
    else
        w->imageId = *c->walkImage + w->animationFrame * 8 + direction;
}
