#include "walker/FestivalPriestLive.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include <stddef.h>
#include "building/BuildingTypeIds.h"
#include "religion/GodIds.h"
#include "walker/TerrainUsageIds.h"
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(WalkerQueryRecord,festivalWaitTicks)==0x164 && offsetof(WalkerQueryRecord,countingAction00b)==0x0b &&
    offsetof(BuildingTypeRecord,buildingType)==0x10,"festival priest fields");

enum { PriestFrames = 12, PriestDanceTicks = 10, };

static void PriestImageGroup(const FestivalPriestLive *c, int32_t home, int32_t *group, uint8_t *appearance)
{
    int32_t type = c->buildings[home].buildingType;
    *group = 0xee; *appearance = 0x28;
    if (type >= 24 && type <= HousePalatialEstate) return;
    switch (type) {
    case Bandstand: case Conservatory: *group = 0xe6; *appearance = 0x10; return;
    case Booth: case SenetHouse: case JugglerSchool: *group = 0xa9; *appearance = 0x0f; return;
    case Pavilion: case DanceSchool: *group = 0xa7; *appearance = 0x11; return;
    case ScribalSchool: case Library: *group = 0x60; *appearance = 0x1d; return;
    case Zoo: *group = 0x2a7; *appearance = 0x69; return;
    case TempleOsiris: case TempleRa: case TemplePtah: case TempleSeth: case TempleBast: case TempleComplexOsiris: case TempleComplexRa: case TempleComplexPtah: case TempleComplexSeth: case TempleComplexBast:
    case TempleGod5: case TempleComplexGod5:
        *appearance = 0x1b;
        switch ((uint32_t)c->templeGod(c->userData, home)) {
        case Osiris: *group = 0xec; return;
        case Ra: *group = 0xf9; return;
        case Seth: *group = 0xe8; return;
        case Bast: *group = 0xf7; return;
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
        w->terrainUsage = TerrainUsageRoads;
        w->festivalWaitTicks = PriestDanceTicks;
        w->destinationX = (int16_t)(*c->festivalX + 2);
        w->destinationY = (int16_t)(*c->festivalY + 2);
        w->actionState = FestivalPriestActionMoving;
        break;
    case FestivalPriestActionGoingToSquare: {
        int32_t x, y;
        w->terrainUsage = TerrainUsageAny;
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
        w->terrainUsage = TerrainUsageRoads;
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
