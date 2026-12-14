#include "walker/FestivalPriestLive.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include <stddef.h>
_Static_assert(offsetof(WalkerQueryRecord,festivalWaitTicks)==0x164 && offsetof(WalkerQueryRecord,countingAction00b)==0x0b &&
    offsetof(BuildingTypeRecord,buildingType)==0x10,"festival priest fields");

enum { PriestFrames = 12, PriestDanceTicks = 10, WalkerStateDead = 2 };

static void PriestImageGroup(const FestivalPriestLive *c, int32_t home, int32_t *group, uint8_t *appearance)
{
    int32_t type = c->buildings[home].buildingType;
    *group = 0xee; *appearance = 0x28;
    if (type >= 24 && type <= 29) return;
    switch (type) {
    case 30: case 34: *group = 0xe6; *appearance = 0x10; return;
    case 31: case 32: case 36: *group = 0xa9; *appearance = 0x0f; return;
    case 33: case 35: *group = 0xa7; *appearance = 0x11; return;
    case 51: case 53: *group = 0x60; *appearance = 0x1d; return;
    case 226: *group = 0x2a7; *appearance = 0x69; return;
    case 60: case 61: case 62: case 63: case 64: case 65: case 66: case 67: case 68: case 69:
    case 151: case 156:
        *appearance = 0x1b;
        switch ((uint32_t)c->templeGod(c->userData, home)) {
        case 0: *group = 0xec; return;
        case 1: *group = 0xf9; return;
        case 3: *group = 0xe8; return;
        case 4: *group = 0xf7; return;
        default: *group = 0xe2; return;
        }
    default: return;
    }
}

void WalkerFestivalPriestActionLive(const FestivalPriestLive *c)
{
    int32_t id = *c->currentWalker, home, speed, group, direction;
    uint8_t appearance;
    WalkerQueryRecord *w = &c->walkers[id];
    speed = c->walkerTypeSpeeds[w->type * 14];
    w->useCrossCountry = 0;
    w->maxRoamLength = 0x180;
    home = w->buildingId;
    if (++w->animationFrame >= PriestFrames) w->animationFrame = 0;
    switch (w->actionState) {
    case FestivalPriestActionCreated:
        w->terrainUsage = 1;
        w->festivalWaitTicks = PriestDanceTicks;
        w->destinationX = (int16_t)(*c->festivalX + 2);
        w->destinationY = (int16_t)(*c->festivalY + 2);
        w->actionState = FestivalPriestActionMoving;
        break;
    case FestivalPriestActionGoingToSquare: {
        int32_t x, y;
        w->terrainUsage = 0;
        if (*c->festivalX == -1 || *c->festivalY == -1) {
            w->state = WalkerStateDead;
            w->imageId = 0;
            return;
        }
        do {
            x = (int32_t)(CrtRandomNext(c->crtRandom) * 5) / 32768 + *c->festivalX;
            y = (int32_t)(CrtRandomNext(c->crtRandom) * 5) / 32768 + *c->festivalY;
            w = &c->walkers[*c->currentWalker];
        } while (x == w->x && y == w->y);
        w->destinationX = (int16_t)x;
        w->destinationY = (int16_t)y;
        w->actionState = FestivalPriestActionMoving;
        break;
    }
    case FestivalPriestActionMoving:
        c->moveTicks(c->userData, id, speed);
        w = &c->walkers[*c->currentWalker];
        if (w->direction == WalkerDirectionArrived) {
            w->direction = w->previousDirection;
            w->actionState = FestivalPriestActionDancing;
        } else if (w->direction == WalkerDirectionLost) {
            w->state = WalkerStateDead;
        } else if (w->direction == WalkerDirectionReroute) {
            c->removeRoute(c->userData, *c->currentWalker);
            w = &c->walkers[*c->currentWalker];
            w->direction = w->previousDirection;
            w->actionState = FestivalPriestActionDancing;
            w->festivalWaitTicks = 0;
        }
        break;
    case FestivalPriestActionDancing:
        if (--w->festivalWaitTicks <= 0) w->state = WalkerStateDead;
        else w->actionState = FestivalPriestActionGoingToSquare;
        break;
    default:
        w->actionState = FestivalPriestActionGoingToSquare;
        w->terrainUsage = 1;
        break;
    }
    PriestImageGroup(c, home, &group, &appearance);
    w = &c->walkers[*c->currentWalker];
    w->countingAction00b = appearance;
    direction = (int8_t)w->direction - *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) *c->imageDirection = direction + 8;
    w->imageId = c->imageGroups[group * 2] + w->animationFrame * 8 + *c->imageDirection;
}
