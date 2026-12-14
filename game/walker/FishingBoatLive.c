#include "walker/FishingBoatLive.h"
#include "walker/WalkerMotionIds.h"
#include <stddef.h>
#include <string.h>
#include "building/BuildingStateIds.h"
_Static_assert(offsetof(WalkerQueryRecord,buildingId)==0x5a && offsetof(WalkerQueryRecord,isBoat)==0x76 &&
    offsetof(WalkerQueryRecord,heightAdjustedTicks)==0x77 && offsetof(WalkerQueryRecord,sourceX)==0x2c &&
    offsetof(WalkerQueryRecord,hitPoints)==0x128 && offsetof(BuildingTypeRecord,boatWalkerId)==0xb4 &&
    offsetof(BuildingTypeRecord,numWorkers)==0x40 && offsetof(BuildingTypeRecord,walkerSpawnDelay)==0x32,
    "fishing boat layout");

enum { 
    RouteReached = 8, RouteFinished = 9, RouteLost = 10,
    SailGroup = 173, FishGroup = 174, SinkGroup = 175, IdleGroup = 176, WreckGroup = 588
    /* 0x00F5611C, 0x00F56124, 0x00F5612C, 0x00F56134, 0x00F56E14 */ };

static WalkerQueryRecord *Current(const FishingBoatLive *c)
{
    return &c->walkers[*c->currentWalker];
}

/* The wharf WORD +0x64 counts the catches waiting to be unloaded. */
static int16_t Catches(const BuildingTypeRecord *b)
{
    return b->wharfCatches;
}

static void Sink(WalkerQueryRecord *w)
{
    if (w->actionState != WalkerActionDying) w->waitTicks = -1;
    w->actionState = WalkerActionDying;
}

static void HeadToWharf(const FishingBoatLive *c, const BuildingTypeRecord *wharf)
{
    WalkerQueryRecord *w;

    c->waterTileNextTo(c->userData, wharf->x, wharf->y, wharf->size);
    w = Current(c);
    w->destinationX = w->sourceX = (int16_t)*c->resultX;
    w->destinationY = w->sourceY = (int16_t)*c->resultY;
    c->detachSlot(c->userData, *c->currentWalker);
}

static void RouteEnd(const FishingBoatLive *c, WalkerQueryRecord *w)
{
    if (w->direction == RouteFinished) c->detachSlot(c->userData, *c->currentWalker);
    else if (w->direction == RouteLost) Sink(w);
}

static void Sail(const FishingBoatLive *c, int32_t speed)
{
    WalkerQueryRecord *w;

    c->move(c->userData, *c->currentWalker, speed);
    w = Current(c);
    w->heightAdjustedTicks = 0;
    if (w->direction == RouteReached) {
        if (c->spaceBlocked(c->userData, *c->currentWalker) == 0) {
            c->detachSlot(c->userData, *c->currentWalker);
            w = Current(c);
            w->destinationX = (int16_t)*c->resultX;
            w->destinationY = (int16_t)*c->resultY;
            w->direction = w->previousDirection;
        } else {
            w = Current(c);
            w->actionState = FishingBoatActionFishing;
            w->waitTicks = 0;
        }
    } else if (w->direction == RouteFinished || w->direction == RouteLost) {
        if (w->hitPoints > 0) --w->hitPoints;
        w->actionState = FishingBoatActionUnloading;
        w->destinationX = w->sourceX;
        w->destinationY = w->sourceY;
    }
}

static void Unload(const FishingBoatLive *c, WalkerQueryRecord *w, const BuildingTypeRecord *wharf)
{
    int32_t percent = c->scaleToPercent(c->userData, wharf->numWorkers,
        c->laborModels[wharf->buildingType * 10]);
    int32_t limit = (102 - percent) * 5;

    if (Catches(wharf) > 0) percent = 0;
    if (*c->sweepCountdown != 0 || percent <= 0) return;
    if (++w->waitTicks < limit) return;
    w->waitTicks = 0;
    if (c->findFishingPoint(c->userData, *c->currentWalker) == 0) return;
    w = Current(c);
    w->actionState = FishingBoatActionSailing;
    w->destinationX = (int16_t)*c->resultX;
    w->destinationY = (int16_t)*c->resultY;
    c->detachSlot(c->userData, *c->currentWalker);
}

static void Image(const FishingBoatLive *c, WalkerQueryRecord *w)
{
    int32_t dir = (int8_t)w->direction < 8 ? (int8_t)w->direction : (int8_t)w->previousDirection;
    int32_t frame;

    dir -= *c->orientation;
    *c->imageDirection = dir;
    if (w->actionState == FishingBoatActionFishing) *c->imageDirection = dir -= 2;
    if (dir < 0) *c->imageDirection = dir += 8;
    switch (w->actionState) {
    case WalkerActionDying:
        if (w->waitTicks < 33) {
            w->imageId = c->imageGroups[SinkGroup][0] + w->waitTicks / 3 + dir / 8;
        } else {
            frame = w->waitTicks - 33;
            if (frame >= 23) frame = 22;
            w->imageId = c->imageGroups[WreckGroup][0] + frame;
        }
        break;
    case FishingBoatActionSailing: case FishingBoatActionToWharf: case FishingBoatActionReturning:
        w->imageId = c->imageGroups[SailGroup][0] + w->animationFrame / 3 * 8 + dir;
        break;
    case FishingBoatActionFishing:
        w->imageId = c->imageGroups[FishGroup][0] + w->waitTicks % 9 * 8 + dir;
        break;
    default:
        w->imageId = c->imageGroups[IdleGroup][0] + dir;
        break;
    }
}

void WalkerFishingBoatActionLive(const FishingBoatLive *c)
{
    int32_t id = *c->currentWalker, speed, wharfId, found;
    WalkerQueryRecord *w = &c->walkers[id];
    BuildingTypeRecord *wharf;

    speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    wharfId = w->buildingId;
    wharf = &c->buildings[wharfId];
    if (wharf->state != BuildingStateInUse) Sink(w);
    if (w->hitPoints <= 0) Sink(w);
    if (w->actionState != FishingBoatActionWaiting && w->actionState != WalkerActionDying && wharf->boatWalkerId != id) {
        found = c->findWharf(c->userData, id);
        if (found != 0) {
            c->buildings[found].boatWalkerId = (int16_t)*c->currentWalker;
            w = Current(c);
            w->buildingId = (int16_t)found;
            w->actionState = FishingBoatActionToWharf;
            wharfId = found;
            HeadToWharf(c, &c->buildings[found]);
        } else {
            Sink(Current(c));
        }
        id = *c->currentWalker;
    }
    w = &c->walkers[id];
    w->isGhost = 0;
    w->isBoat = 1;
    if (++w->animationFrame >= 12) w->animationFrame = 0;
    w->cartImageId = 0;
    switch (w->actionState) {
    case FishingBoatActionWaiting:
        if (++w->waitTicks < 50) break;
        w->waitTicks = 0;
        if (w->buildingId == 0) break;
        w->actionState = FishingBoatActionToWharf;
        c->buildings[w->buildingId].boatWalkerId = (int16_t)id;
        HeadToWharf(c, &c->buildings[wharfId]);
        break;
    case FishingBoatActionSailing:
        Sail(c, speed);
        break;
    case FishingBoatActionFishing:
        if (++w->waitTicks < 200) break;
        w->waitTicks = 0;
        w->actionState = FishingBoatActionReturning;
        w->destinationX = w->sourceX;
        w->destinationY = w->sourceY;
        c->detachSlot(c->userData, id);
        break;
    case FishingBoatActionToWharf:
        c->move(c->userData, id, speed);
        w = Current(c);
        w->heightAdjustedTicks = 0;
        if (w->direction == RouteReached) {
            w->actionState = FishingBoatActionUnloading;
            w->waitTicks = 0;
        } else RouteEnd(c, w);
        break;
    case FishingBoatActionUnloading:
        Unload(c, w, &c->buildings[wharfId]);
        break;
    case FishingBoatActionReturning:
        c->move(c->userData, id, speed);
        w = Current(c);
        w->heightAdjustedTicks = 0;
        if (w->direction == RouteReached) {
            int16_t count;
            w->actionState = FishingBoatActionUnloading;
            w->waitTicks = 0;
            wharf = &c->buildings[wharfId];
            wharf->walkerSpawnDelay = 1;
            count = (int16_t)(Catches(wharf) + 1);
            wharf->wharfCatches = count;
        } else RouteEnd(c, w);
        break;
    case WalkerActionDying:
        break;
    default:
        w->actionState = FishingBoatActionWaiting;
        break;
    }
    w = Current(c);
    if (w->actionState == WalkerActionDying) c->corpseTick(c->userData, *c->currentWalker);
    Image(c, Current(c));
}
