#include "walker/MarketBuyerLive.h"
#include "walker/WalkerActionIds.h"
#include "walker/TerrainUsageIds.h"
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"

enum {   RouteReached = 8, RouteFinished = 9, RouteLost = 10,
    BuyerGroup = 55, BuyerCorpseGroup = 56, /* 0x00F55D6C/0x00F55D74 */ BuyerRoamLength = 800, FerryWaitLimit = 100 };

static WalkerQueryRecord *Buyer(const MarketBuyerLive *c)
{
    return &c->walkers[*c->currentWalker];
}

static void GoHome(const MarketBuyerLive *c, WalkerQueryRecord *w, int32_t id)
{
    w->actionState = MarketBuyerActionReturnHome;
    w->destinationX = w->sourceX;
    w->destinationY = w->sourceY;
    c->detachSlot(c->userData, id);
}

void WalkerMarketBuyerActionLive(const MarketBuyerLive *c) /* 0x00496140 */
{
    int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = Buyer(c);
    const int32_t speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    const int32_t bazaarId = w->buildingId;
    const BuildingTypeRecord *bazaar = &c->buildings[bazaarId];
    int32_t dir;

    w->terrainUsage = TerrainUsageRoads;
    w->useCrossCountry = 0;
    w->maxRoamLength = BuyerRoamLength;
    if (bazaar->state != BuildingStateInUse) w->state = WalkerStateDead;
    /* A bazaar keeps two buyer slots: +0x2C and +0xB6. */
    if (bazaar->walkerId2 != id && bazaar->shipwrightBoatId != id) w->state = WalkerStateDead;
    if (++w->animationFrame >= 12) w->animationFrame = 0;
    switch (w->actionState) {
    case WalkerActionDying:
        c->corpseTick(c->userData, id);
        break;
    case WalkerActionFighting:
        c->melee(c->userData, id);
        break;
    case WalkerActionOnFerry:
        w->imageId = 0;
        break;
    case WalkerActionWaitingForFerry:
        w->animationFrame = 0;
        if (++w->waitTicks > FerryWaitLimit) {
            w->waitTicks = 0;
            if (!c->queuedForFerry(c->userData, id)) Buyer(c)->actionState = MarketBuyerActionReturnHome;
        }
        break;
    case MarketBuyerActionToSource:
        c->move(c->userData, id, speed);
        id = *c->currentWalker;
        w = Buyer(c);
        if (w->direction == RouteReached)
            c->shop(c->userData, id, bazaarId, w->entertainmentBuildingId);
        else if (w->direction > RouteReached && w->direction <= RouteLost)
            GoHome(c, w, id);
        break;
    case MarketBuyerActionReturnHome:
        c->move(c->userData, id, speed);
        id = *c->currentWalker;
        w = Buyer(c);
        if (w->direction == RouteReached || w->direction == RouteLost) w->state = WalkerStateDead;
        else if (w->direction == RouteFinished) c->detachSlot(c->userData, id);
        break;
    default:
        GoHome(c, w, id);
        break;
    }
    id = *c->currentWalker;
    w = Buyer(c);
    dir = (int8_t)w->direction - *c->orientation;
    *c->imageDirection = dir;
    if (dir < 0) *c->imageDirection = dir += 8;
    if (w->actionState == WalkerActionDying)
        w->imageId = c->imageGroups[BuyerCorpseGroup][0] + c->corpseOffsets[w->waitTicks / 2];
    else
        w->imageId = c->imageGroups[BuyerGroup][0] + w->animationFrame * 8 + dir;
}
