#include "walker/FrogLive.h"
#include "core/NativeFieldView.h"
#include "runtime/FormatUnbounded.h"
#include <stddef.h>
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(BuildingTypeRecord,immigrantWalkerId)==0x2e && offsetof(BuildingTypeRecord,housePopulation)==0x1c &&
    offsetof(BuildingTypeRecord,distanceFromEntry)==0x20 && offsetof(WalkerQueryRecord,targetBuildingId)==0x5c &&
    offsetof(WalkerQueryRecord,crossCountryTerrainTimer)==0x40, "frog fields");

enum { Corpse = 4, Waiting = 8, Hopping = 9, Jumping = 10, FrogFrames = 9, FrogTerrainUsage = 6,
    HomeRoadRadius = 2, HopChance = 50, BlockedWaitTicks = 1, PlagueDivisor = 51, PlagueTickUnit = 16,
    FrogStateReached = 2,
    Arrived = 8, Blocked = 9, Lost = 10,  };

static WalkerQueryRecord *CurrentFrog(const FrogLive *c)
{
    return &c->walkers[*c->currentWalker];
}

static void FrogDebug(const FrogLive *c, const char *format, int32_t id)
{
    char text[0x1f4];
    FormatUnbounded(text, format, id);
    c->outputDebug(c->userData, text);
}

static void FrogHop(const FrogLive *c, BuildingTypeRecord *home, int32_t speed)
{
    WalkerQueryRecord *w = CurrentFrog(c);
    w->isGhost = 0;
    RandomGeneratorAdvance(&c->random);
    if ((int32_t)(c->random.values->random1_15Bit % 100u) < HopChance)
        c->moveTicks(c->userData, *c->currentWalker, speed);
    w = CurrentFrog(c);
    if (w->direction == Blocked) {
        w->actionState = Waiting;
        w->waitTicks = BlockedWaitTicks;
        c->removeRoute(c->userData, *c->currentWalker);
    } else if (w->direction == Lost) {
        FrogDebug(c, "Trapped frog %d\n", *c->currentWalker);
        home->immigrantWalkerId = 0;
        home->distanceFromEntry = 0;
        CurrentFrog(c)->state = WalkerStateDead;
    } else if (w->direction == Arrived) {
        w->actionState = Jumping;
        w->destinationX = home->x;
        w->destinationY = home->y;
        c->setCrossCountry(c->userData, *c->currentWalker, w->crossCountryX, w->crossCountryY,
            w->destinationX * 15, w->destinationY * 15, 0);
        CurrentFrog(c)->roamLength = 0;
    }
}

static void FrogJump(const FrogLive *c, BuildingTypeRecord *home)
{
    WalkerQueryRecord *w = CurrentFrog(c);
    int32_t ticks;
    w->useCrossCountry = 1;
    w->isGhost = 1;
    if (c->moveCrossCountry(c->userData, *c->currentWalker, 1) == 1) {
        CurrentFrog(c)->state = WalkerStateDead;
        c->spawnDisplaced(c->userData, *c->currentPlayer, home->x, home->y, home->housePopulation);
        ticks = *c->plagueCountdown / PlagueDivisor / PlagueTickUnit;
        home->housePopulation = 0;
        home->houseDiseaseState = FrogStateReached;
        home->houseDiseaseCountdown = ticks < 1 ? 1 : ticks;
        home->immigrantWalkerId = 0;
        FrogDebug(c, "Frog %d reached house\n", *c->currentWalker);
    }
    w = CurrentFrog(c);
    w->isGhost = w->crossCountryTerrainTimer ? 1 : 0;
}

void WalkerFrogActionLive(const FrogLive *c)
{
    int32_t id = *c->currentWalker, speed, direction;
    WalkerQueryRecord *w = &c->walkers[id];
    BuildingTypeRecord *home;
    w->terrainUsage = FrogTerrainUsage;
    w->cartImageId = 0;
    speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    home = &c->buildings[w->targetBuildingId];
    if (home->state != BuildingStateInUse || home->immigrantWalkerId != id || home->houseSize == 0) {
        w->state = WalkerStateDead;
        return;
    }
    if (++w->animationFrame >= FrogFrames) w->animationFrame = 0;
    switch (w->actionState) {
    case Corpse: c->corpseTick(c->userData, id); break;
    case Waiting:
        w->isGhost = 1;
        w->animationFrame = 0;
        if (--w->waitTicks > 0) break;
        if (!c->roadWithin(c->userData, home->x, home->y, home->size, HomeRoadRadius)) {
            CurrentFrog(c)->state = WalkerStateDead;
            break;
        }
        w = CurrentFrog(c);
        w->actionState = Hopping;
        w->destinationX = (int16_t)*c->resultX;
        w->destinationY = (int16_t)*c->resultY;
        w->roamLength = 0;
        break;
    case Hopping: FrogHop(c, home, speed); break;
    case Jumping: FrogJump(c, home); break;
    default: w->actionState = Waiting; break;
    }
    w = CurrentFrog(c);
    direction = (int8_t)w->direction - *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) {
        direction += 8;
        *c->imageDirection = direction;
    }
    if (w->actionState == Corpse)
        w->imageId = *c->deathImage + c->corpseOffsets[w->waitTicks / 2];
    else
        w->imageId = *c->walkImage + w->animationFrame * 8 + direction;
}
