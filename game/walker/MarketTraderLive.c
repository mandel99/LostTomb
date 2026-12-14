#include "walker/MarketTraderLive.h"
#include "walker/WalkerActionIds.h"
#include <stddef.h>
#include "building/BuildingStateIds.h"
#include "walker/TerrainUsageIds.h"
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(WalkerQueryRecord,roamLength)==0x44 &&
    offsetof(WalkerQueryRecord,maxRoamLength)==0x42 &&
    offsetof(WalkerQueryRecord,buildingId)==0x5A, "market trader walker fields");
_Static_assert(offsetof(BuildingTypeRecord,walkerId)==0x2A &&
    offsetof(BuildingTypeRecord,traderWalkerId)==0xB4, "market trader building fields");

enum {  RoamLength = 384,  
    AnimationFrames = 12, Directions = 8,
    EmptyReturnLength = 96 };

void WalkerMarketTraderActionLive(const MarketTraderLive *c)
{
    int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = &c->walkers[id];
    const int32_t market = w->buildingId;
    const BuildingTypeRecord *b = &c->buildings[market];
    int32_t direction;
    w->terrainUsage = TerrainUsageRoads;
    w->useCrossCountry = 0;
    w->maxRoamLength = RoamLength;
    if (b->state != BuildingStateInUse) w->state = WalkerStateDead;
    if (b->walkerId != id && b->traderWalkerId != id) w->state = WalkerStateDead;
    w->animationFrame = (uint8_t)(w->animationFrame + 1);
    if (w->animationFrame >= AnimationFrames) w->animationFrame = 0;
    if (w->actionState == ServiceRoamerActionRoaming) {
        const int32_t stock = c->foodStock(c->userData, market) +
            c->goodsStock(c->userData, market);
        w = &c->walkers[*c->currentWalker];
        /* Nothing left to sell: head back once 96 roaming steps are done. */
        if (w->roamLength >= EmptyReturnLength && stock <= 0)
            w->roamLength = w->maxRoamLength;
    }
    c->roam(c->userData);
    w = &c->walkers[*c->currentWalker];
    direction = (int8_t)w->direction - *c->orientation;
    if (direction < 0) direction += Directions;
    *c->imageDirection = direction;
    if (w->actionState == WalkerActionDying)
        w->imageId = c->corpseOffsets[w->waitTicks / 2] + *c->corpseImage;
    else
        w->imageId = *c->walkImage + w->animationFrame * 8 + direction;
}
