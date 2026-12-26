#include "walker/FiremanLive.h"
#include "building/BuildingTypeIds.h"
#include "walker/WalkerActionIds.h"
#include <string.h>
#include "walker/TerrainUsageIds.h"
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"
#include "core/OriginalBugFixes.h"

enum {    MaxRoam = 640,
    WalkGroup = 45, CorpseGroup = 46, DouseGroup = 47, /* 0x00F55D1C, 0x00F55D24, 0x00F55D2C */
    DouseSound = 0x9D, DouseFrames = 36 };

static WalkerRecord *Current(const FiremanLive *c)
{
    return &c->walkers[*c->currentWalker];
}

/* Start the trip across country to (x, y). */
static void LeaveFor(const FiremanLive *c, WalkerRecord *w, int16_t x, int16_t y)
{
    w->actionState = FiremanActionLeaving;
    w->destinationX = x;
    w->destinationY = y;
    c->crossCountrySetup(c->userData, *c->currentWalker, w->crossCountryX, w->crossCountryY,
        w->destinationX * 15, w->destinationY * 15, 0);
    Current(c)->roamLength = 0;
}

/* Walk back along the road from the tile found by the road search. */
static int ReturnHome(const FiremanLive *c, const BuildingRecord *home)
{
    WalkerRecord *w;
    if (!c->roadWithin(c->userData, home->x, home->y, home->size, 2)) {
        Current(c)->state = WalkerStateDead;
        return 0;
    }
    w = Current(c);
    w->actionState = FiremanActionReturning;
    w->destinationX = (int16_t)*c->resultX;
    w->destinationY = (int16_t)*c->resultY;
    c->detachSlot(c->userData, *c->currentWalker);
    return 1;
}

static void Douse(const FiremanLive *c, WalkerRecord *w)
{
    BuildingRecord *fire = &c->buildings[w->entertainmentBuildingId];
    int32_t dx, dy, direction;

    dx = w->x > fire->x ? w->x - fire->x : w->x < fire->x ? fire->x - w->x : 0;
    *c->distanceX = dx;
    dy = w->y > fire->y ? w->y - fire->y : w->y < fire->y ? fire->y - w->y : 0;
    *c->distanceY = dy;
    if (dx < dy) dx = dy;
    if (fire->state != BuildingStateInUse || fire->buildingType != BurningRuin || dx >= 2) {
        w->waitTicks = 1;
    } else {
        fire->ruinTimer = 32;
        c->playSound(c->userData, DouseSound);
    }
    w = Current(c);
    direction = c->directionTo(c->userData, w->x, w->y, fire->x, fire->y);
    w->attackDirection = (uint8_t)direction;
    if ((int8_t)direction >= 8) w->attackDirection = 0;
    if (--w->waitTicks > 0 || (int16_t)w->carriedAmount < DouseFrames) return;
    w->attackTimer = 20;
    if (c->dispatchToFire(c->userData, *c->currentWalker)) return;
    (void)ReturnHome(c, &c->buildings[Current(c)->buildingId]);
}

void WalkerFiremanActionLive(const FiremanLive *c)
{
    WalkerRecord *w = Current(c);
    const int32_t homeId = w->buildingId;
    const int32_t speed = c->walkerTypes[w->type].speed;
    const BuildingRecord *home = &c->buildings[homeId];
    int32_t direction, group;

    w->terrainUsage = TerrainUsageRoads;
    w->useCrossCountry = 0;
    w->maxRoamLength = MaxRoam;
    if (home->state != BuildingStateInUse || home->walkerId != *c->currentWalker) w->state = WalkerStateDead;
    if (++w->animationFrame >= 12) w->animationFrame = 0;
    c->dispatchToFire(c->userData, *c->currentWalker);
    w = Current(c);
    switch (w->actionState) {
    case WalkerActionFighting: c->melee(c->userData, *c->currentWalker); break;
    case WalkerActionDying: c->corpseTick(c->userData, *c->currentWalker); break;
    case FiremanActionAtHome:
        w->isGhost = 1;
        w->animationFrame = 0;
        if (--w->waitTicks > 0) break;
        if (!c->roadWithin(c->userData, home->x, home->y, home->size, 2)) {
            Current(c)->state = WalkerStateDead;
            break;
        }
        if (OriginalBugFixes) {
            /* Fix of an original game bug: leave by the home road that was found
               (the road access), the tile the fireman also returns to. */
            LeaveFor(c, Current(c), (int16_t)*c->resultX, (int16_t)*c->resultY);
        } else {
            LeaveFor(c, Current(c), home->roadAccessX, home->roadAccessY);
        }
        break;
    case FiremanActionLeaving:
        w->useCrossCountry = 1;
        w->isGhost = 1;
        if (c->moveCrossCountry(c->userData, *c->currentWalker, 1) != 1) break;
        w = Current(c);
        if (c->buildingIds[w->gridOffset] == homeId) {
            w->state = WalkerStateDead;
            break;
        }
        w->actionState = FiremanActionRoaming;
        c->patrol(c->userData, *c->currentWalker);
        Current(c)->roamLength = 0;
        break;
    case FiremanActionRoaming:
        w->isGhost = 0;
        if (++w->roamLength >= w->maxRoamLength) {
            if (!c->roadWithin(c->userData, home->x, home->y, home->size, 2)) {
                Current(c)->state = WalkerStateDead;
                c->roamUpdate(c->userData, *c->currentWalker, 1);
                break;
            }
            w = Current(c);
            w->actionState = FiremanActionReturning;
            w->destinationX = (int16_t)*c->resultX;
            w->destinationY = (int16_t)*c->resultY;
            c->detachSlot(c->userData, *c->currentWalker);
        }
        c->roamUpdate(c->userData, *c->currentWalker, 1);
        break;
    case FiremanActionReturning:
        c->move(c->userData, *c->currentWalker, speed);
        w = Current(c);
        if (w->direction == WalkerDirectionReroute || w->direction == WalkerDirectionLost) w->state = WalkerStateDead;
        else if (w->direction == WalkerDirectionArrived) LeaveFor(c, w, home->x, home->y);
        break;
    case FiremanActionGoingToFire:
        w->terrainUsage = TerrainUsageAny;
        c->move(c->userData, *c->currentWalker, speed);
        w = Current(c);
        if (w->direction == WalkerDirectionReroute || w->direction == WalkerDirectionLost) {
            w->state = WalkerStateDead;
        } else if (w->direction == WalkerDirectionArrived) {
            w->actionState = FiremanActionDousing;
            c->detachSlot(c->userData, *c->currentWalker);
            w = Current(c);
            w->roamLength = 0;
            w->waitTicks = 50;
            w->carriedAmount = 0;
        }
        break;
    case FiremanActionDousing: Douse(c, w); break;
    default: w->actionState = FiremanActionAtHome; break;
    }
    w = Current(c);
    if (w->actionState == FiremanActionDousing || w->actionState == WalkerActionFighting) direction = (int8_t)w->attackDirection;
    else direction = (int8_t)w->direction < 8 ? (int8_t)w->direction : (int8_t)w->previousDirection;
    direction -= *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) {
        direction += 8;
        *c->imageDirection = direction;
    }
    if (w->actionState == FiremanActionDousing) {
        const int16_t frame = (int16_t)(w->carriedAmount + 1);
        w->carriedAmount = (uint16_t)frame;
        w->imageId = c->imageGroups[DouseGroup][0] + (frame >= DouseFrames ? 0 : frame * 8) + direction;
    } else if (w->actionState == WalkerActionFighting) {
        w->imageId = c->imageGroups[WalkGroup][0] + direction;
    } else if (w->actionState == WalkerActionDying) {
        w->imageId = c->corpseOffsets[w->waitTicks / 2] + c->imageGroups[CorpseGroup][0];
    } else {
        group = WalkGroup;
        w->imageId = c->imageGroups[group][0] + w->animationFrame * 8 + direction;
    }
}
