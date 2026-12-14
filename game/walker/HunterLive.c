#include "walker/HunterLive.h"
#include "walker/WalkerActionIds.h"
#include <stddef.h>
#include "walker/WalkerStateIds.h"
#include "building/BuildingStateIds.h"
_Static_assert(offsetof(WalkerQueryRecord,hunterBuildingId)==0x138 && offsetof(WalkerQueryRecord,actionStateBeforeWait)==0x10 &&
    offsetof(BuildingTypeRecord,storageLinkAmount)==0x3c, "hunter fields");

enum { HunterFrames = 12, ShotFrames = 12, SearchRange = 1000, ChaseRange = 6, HomeSearchRange = 100,
    ShootDistance = 2, ShootTicks = 300, SoundTick = 9, ArrowProjectile = 0x4a, RetryTicks = 20,
    PackTicks = 18, FerryWaitTicks = 100, CarcassAmount = 100, HunterTerrainUsage = 3,
    Arrived = 8, Blocked = 9, Lost = 10, };

/* Image groups per palette: walk, death, shoot, carry, pack, fight, carrying fight. */
static const int32_t HunterGroups[3][7] = {
    { 0xdf, 0xe0, 0xe1, 0xdf, 0xdf, 0xe1, 0xe1 },
    { 0x265, 0x266, 0x267, 0x26b, 0x26a, 0x268, 0x269 },
    { 0x54, 0x55, 0x56, 0x5a, 0x59, 0x57, 0x58 } };
enum { GroupWalk, GroupDeath, GroupShoot, GroupCarry, GroupPack, GroupFight, GroupCarryFight };

static WalkerQueryRecord *CurrentHunter(const HunterLive *c)
{
    return &c->walkers[*c->currentWalker];
}

static void HunterGoHome(const HunterLive *c, WalkerQueryRecord *w, int32_t action)
{
    const BuildingTypeRecord *home = &c->buildings[w->buildingId];
    w->actionState = (uint8_t)action;
    w->destinationX = home->roadAccessX;
    w->destinationY = home->roadAccessY;
}

/* Native leaves game that is already being carried off (action 12) unclaimed. */
static void HunterChase(const HunterLive *c, int32_t prey)
{
    int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = &c->walkers[id], *p = &c->walkers[prey];
    w->destinationX = p->x;
    w->destinationY = p->y;
    w->hunterPreyId = (int16_t)prey;
    c->removeRoute(c->userData, id);
    if (p->actionState == HunterActionReturning) return;
    w = CurrentHunter(c);
    p->hunterBuildingId = w->buildingId;
    w->actionState = HunterActionChasing;
}

static void HunterCloseIn(const HunterLive *c, int32_t prey)
{
    WalkerQueryRecord *w, *p = &c->walkers[prey];
    int32_t dx, dy;
    c->removeRoute(c->userData, *c->currentWalker);
    w = CurrentHunter(c);
    w->destinationX = p->x;
    w->destinationY = p->y;
    if (p->actionState == HunterActionReturning) return;
    p->hunterBuildingId = w->buildingId;
    dx = w->x > p->x ? w->x - p->x : w->x < p->x ? p->x - w->x : 0;
    *c->distanceX = dx;
    dy = w->y > p->y ? w->y - p->y : w->y < p->y ? p->y - w->y : 0;
    *c->distanceY = dy;
    if ((dx < dy ? dy : dx) > ShootDistance) return;
    w->destinationX = p->x;
    w->destinationY = p->y;
    w->direction = (uint8_t)c->targetDirection(c->userData, w->x, w->y, p->x, p->y);
    w->actionState = HunterActionShooting;
    w->waitTicks = 0;
}

static void HunterRouteEnd(const HunterLive *c, WalkerQueryRecord *w)
{
    if (w->direction == Blocked) c->removeRoute(c->userData, *c->currentWalker);
    else if (w->direction == Lost) w->state = WalkerStateDead;
}

static void HunterImage(const HunterLive *c, int32_t shotFrame)
{
    WalkerQueryRecord *w = CurrentHunter(c);
    const int32_t *g = HunterGroups[*c->palette < 2 ? *c->palette : 2];
    int32_t direction = (int8_t)w->direction - *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) *c->imageDirection = direction + 8;
#define GROUP(n) c->imageGroups[g[n] * 2]
    switch (w->actionState) {
    case WalkerActionDying: w->imageId = GROUP(GroupDeath) + c->corpseOffsets[w->waitTicks / 2]; return;
    case WalkerActionFighting:
        w->imageId = GROUP(w->actionStateBeforeWait == HunterActionReturning ? GroupCarryFight : GroupFight) +
            w->animationFrame * 8 + *c->imageDirection;
        return;
    case WalkerActionOnFerry: return;
    case WalkerActionWaitingForFerry:
        w->imageId = GROUP(w->actionStateBeforeWait == HunterActionReturning ? GroupCarry : GroupWalk) + *c->imageDirection;
        return;
    case HunterActionPacking: w->imageId = GROUP(GroupPack) + w->waitTicks * 8 + *c->imageDirection; return;
    case HunterActionReturning: w->imageId = GROUP(GroupCarry) + w->animationFrame * 8 + *c->imageDirection; return;
    case HunterActionResting: w->imageId = 0; return;
    case HunterActionShooting: w->imageId = GROUP(GroupShoot) + shotFrame * 8 + *c->imageDirection; return;
    default: w->imageId = GROUP(GroupWalk) + w->animationFrame * 8 + *c->imageDirection; return;
    }
#undef GROUP
}

void WalkerHunterActionLive(const HunterLive *c)
{
    int32_t id = *c->currentWalker, speed, prey, wrapped = 0, shotFrame = 0, limit;
    WalkerQueryRecord *w = &c->walkers[id];
    w->terrainUsage = HunterTerrainUsage;
    w->useCrossCountry = 0;
    w->isGhost = 0;
    speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    if (c->buildings[w->buildingId].state != BuildingStateInUse) {
        w->state = WalkerStateDead;
        return;
    }
    if (++w->animationFrame >= HunterFrames) {
        w->animationFrame = 0;
        wrapped = 1;
    }
    switch (w->actionState) {
    case WalkerActionFighting: c->melee(c->userData, id); break;
    case WalkerActionDying: c->corpseTick(c->userData, id); break;
    case HunterActionResting:
        w->isGhost = 1;
        if (--w->waitTicks <= 0) {
            w->actionState = HunterActionSearching;
            w->animationFrame = 0;
        }
        break;
    case HunterActionSearching:
        --w->waitTicks;
        w->direction = w->previousDirection;
        if (w->waitTicks > 0) break;
        prey = c->findPrey(c->userData, w->x, w->y, SearchRange);
        if (prey) {
            HunterChase(c, prey);
            break;
        }
        w = CurrentHunter(c);
        HunterGoHome(c, w, HunterActionGoingHome);
        if (w->destinationX == w->x && w->destinationY == w->y) {
            w->isGhost = 1;
            w->state = WalkerStateDead;
            return;
        }
        c->removeRoute(c->userData, *c->currentWalker);
        break;
    case HunterActionChasing:
        c->moveTicks(c->userData, id, speed);
        w = CurrentHunter(c);
        if (w->direction == Blocked) {
            c->removeRoute(c->userData, *c->currentWalker);
            w = CurrentHunter(c);
            w->actionState = HunterActionSearching;
            w->waitTicks = RetryTicks;
        } else if (w->direction == Lost) {
            w->state = WalkerStateDead;
        } else if (wrapped || w->direction == Arrived) {
            prey = c->findPrey(c->userData, w->x, w->y, ChaseRange);
            if (prey) {
                HunterCloseIn(c, prey);
            } else {
                w = CurrentHunter(c);
                if (w->direction == Arrived) HunterGoHome(c, w, HunterActionGoingHome);
            }
        }
        break;
    case HunterActionShooting:
        shotFrame = w->waitTicks;
        if (w->waitTicks == SoundTick) {
            if (*c->palette == 0) c->playSound(c->userData, *c->currentWalker, 0x10, 2);
            if (*c->palette == 1) c->playSound(c->userData, *c->currentWalker, 0xe, 2);
            if (*c->palette == 2) c->playSound(c->userData, *c->currentWalker, 0xf, 2);
            w = CurrentHunter(c);
            c->createProjectile(c->userData, *c->currentWalker, w->x, w->y, w->destinationX,
                w->destinationY, ArrowProjectile);
        }
        if (shotFrame >= ShotFrames) shotFrame = 0;
        w = CurrentHunter(c);
        if (++w->waitTicks > ShootTicks) w->actionState = HunterActionSearching;
        break;
    case HunterActionToCarcass:
        c->moveTicks(c->userData, id, speed);
        w = CurrentHunter(c);
        if (w->direction == Arrived) {
            WalkerQueryRecord *p = &c->walkers[w->hunterPreyId];
            if (w->hunterPreyId != 0 && p->gridOffset == w->gridOffset && p->state != WalkerStateUnused &&
                p->actionState == HunterActionReturning) {
                p->state = WalkerStateDead;
                w->actionState = HunterActionPacking;
                w->waitTicks = 0;
            } else {
                w->actionState = HunterActionSearching;
                w->waitTicks = RetryTicks;
            }
        } else if (w->direction == Blocked) {
            c->removeRoute(c->userData, *c->currentWalker);
            w = CurrentHunter(c);
            w->actionState = HunterActionSearching;
            w->waitTicks = 0;
        } else if (w->direction == Lost) {
            w->state = WalkerStateDead;
        }
        break;
    case HunterActionPacking:
        limit = *c->palette ? PackTicks : 0;
        if (++w->waitTicks > limit) {
            HunterGoHome(c, w, HunterActionReturning);
            c->removeRoute(c->userData, *c->currentWalker);
        }
        break;
    case HunterActionReturning:
        c->moveTicks(c->userData, id, speed);
        w = CurrentHunter(c);
        if (w->direction == Arrived) {
            w->state = WalkerStateDead;
            c->buildings[w->buildingId].storageLinkAmount += CarcassAmount;
        } else {
            HunterRouteEnd(c, w);
        }
        break;
    case HunterActionGoingHome:
        c->moveTicks(c->userData, id, speed);
        if (wrapped) {
            w = CurrentHunter(c);
            prey = c->findPrey(c->userData, w->x, w->y, HomeSearchRange);
            if (prey) HunterChase(c, prey);
        }
        w = CurrentHunter(c);
        if (w->direction == Arrived) {
            c->removeRoute(c->userData, *c->currentWalker);
            w = CurrentHunter(c);
            w->state = WalkerStateDead;
            w->waitTicks = 0;
        } else {
            HunterRouteEnd(c, w);
        }
        break;
    case WalkerActionWaitingForFerry:
        w->animationFrame = 0;
        if (++w->waitTicks > FerryWaitTicks) {
            w->waitTicks = 0;
            if (!(uint8_t)c->queuedForFerry(c->userData, *c->currentWalker))
                CurrentHunter(c)->actionState = HunterActionSearching;
        }
        break;
    case WalkerActionOnFerry: w->isGhost = 1; break;
    default: w->actionState = HunterActionSearching; break;
    }
    HunterImage(c, shotFrame);
}
