#include "walker/LocustLive.h"
#include "walker/WalkerActionIds.h"
#include <stddef.h>
#include "walker/TerrainUsageIds.h"
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(WalkerQueryRecord,terrainUsage)==0x72 && offsetof(WalkerQueryRecord,isGhost)==0x65 &&
    offsetof(WalkerQueryRecord,cartImageId)==0x180 && offsetof(WalkerQueryRecord,slotLinkId)==0x3a &&
    offsetof(WalkerQueryRecord,relatedBuildingId5c)==0x5c && offsetof(BuildingTypeRecord,farmProgress)==0x54 &&
    offsetof(BuildingTypeRecord,immigrantWalkerId)==0x2e && offsetof(BuildingTypeRecord,distanceFromEntry)==0x20,
    "locust walker layout");

enum {   RouteReached = 8, RouteFinished = 9, RouteLost = 10,
    SwarmGroup = 689, EatGroup = 691 /* 0x00F5713C, 0x00F5714C */ };

static WalkerQueryRecord *Current(const LocustLive *c)
{
    return &c->walkers[*c->currentWalker];
}

static void Travel(const LocustLive *c, BuildingTypeRecord *farm, int32_t speed)
{
    WalkerQueryRecord *w = Current(c);

    w->isGhost = 0;
    c->move(c->userData, *c->currentWalker, speed);
    w = Current(c);
    if (w->direction == RouteFinished) {
        w->actionState = LocustActionApproach;
        w->waitTicks = 1;
        c->detachSlot(c->userData, *c->currentWalker);
    } else if (w->direction == RouteLost) {
        farm->immigrantWalkerId = 0;
        farm->distanceFromEntry = 0;
        w->state = WalkerStateDead;
    } else if (w->direction == RouteReached) {
        w->actionState = LocustActionEat;
        w->destinationX = farm->x;
        w->destinationY = farm->y;
    }
}

static void Eat(const LocustLive *c, WalkerQueryRecord *w, BuildingTypeRecord *farm)
{
    int32_t countdown = *c->locustCountdown, width, r;

    if (farm->farmProgress > countdown - 1000) farm->farmProgress = (int16_t)(countdown - 1000);
    if (farm->farmProgress < 0) farm->farmProgress = 0;
    if (countdown > 1000) return;
    w->actionState = LocustActionLeave;
    RandomGeneratorAdvance(&c->random);
    width = *c->mapWidth;
    r = (int32_t)c->random.values->random1_15Bit % (width / 4);
    w->destinationX = (int16_t)(width * 3 / 8 - r + 2);
    w->destinationY = (int16_t)(width * 7 / 8 - r - 2);
    w->roamLength = 0;
}

void WalkerLocustActionLive(const LocustLive *c)
{
    WalkerQueryRecord *w = Current(c);
    BuildingTypeRecord *farm;
    int32_t speed;

    w->terrainUsage = TerrainUsageUnrestricted;
    w->cartImageId = 0;
    speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    farm = &c->buildings[w->relatedBuildingId5c];
    if (farm->state != BuildingStateInUse) {
        w->state = WalkerStateDead;
        return;
    }
    if (++w->animationFrame >= 6) w->animationFrame = 0;
    switch (w->actionState) {
    case WalkerActionDying:
        c->corpseTick(c->userData, *c->currentWalker);
        break;
    case LocustActionApproach:
        w->isGhost = 1;
        w->animationFrame = 0;
        if (--w->waitTicks > 0) break;
        c->routeStart(c->userData, *c->currentWalker);
        w = Current(c);
        if (w->slotLinkId <= 0) w->state = WalkerStateDead;
        else w->actionState = LocustActionTravel;
        break;
    case LocustActionTravel:
        Travel(c, farm, speed);
        break;
    case LocustActionEat:
        Eat(c, w, farm);
        break;
    case LocustActionLeave:
        w->isGhost = 0;
        c->move(c->userData, *c->currentWalker, speed);
        w = Current(c);
        if (w->direction == RouteFinished || w->direction == RouteLost || w->direction == RouteReached)
            w->state = WalkerStateDead;
        break;
    default:
        w->actionState = LocustActionApproach;
        break;
    }
    w = Current(c);
    w->imageId = c->imageGroups[w->actionState == LocustActionEat ? EatGroup : SwarmGroup][0] + w->animationFrame;
}
