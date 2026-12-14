#include "walker/LawWalkersLive.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include <stddef.h>
#include "walker/TerrainUsageIds.h"
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(BuildingTypeRecord,walkerId)==0x2a && offsetof(WalkerQueryRecord,targetWalkerId)==0x82,
    "law walker fields");

enum { LawFrames = 12, MaxRoam = 0x280, HomeRoadRadius = 2,  };

static int32_t ConstableHomeRoad(const ConstableLive *c, const BuildingTypeRecord *b)
{
    return c->roadWithin(c->userData, b->x, b->y, b->size, HomeRoadRadius);
}

static void ConstableCrossToDestination(const ConstableLive *c, int32_t id)
{
    WalkerQueryRecord *w = &c->walkers[id];
    c->setCrossCountry(c->userData, id, w->crossCountryX, w->crossCountryY,
        w->destinationX * 15, w->destinationY * 15, 0);
    c->walkers[*c->currentWalker].roamLength = 0;
}

/* Native returns to the shared image tail for directions 9 and 10 by killing the walker. */
static int32_t ConstableBlocked(WalkerQueryRecord *w)
{
    if (w->direction == WalkerDirectionReroute || w->direction == WalkerDirectionLost) {
        w->state = WalkerStateDead;
        return 1;
    }
    return 0;
}

static void LocalLawWalkerAction(const ConstableLive *c, const int32_t *walkImage, const int32_t *deathImage,
    const int32_t *attackImage, int32_t constable)
{
    int32_t id = *c->currentWalker, home, speed, direction, frame;
    WalkerQueryRecord *w = &c->walkers[id];
    const BuildingTypeRecord *b;
    w->terrainUsage = TerrainUsageRoads;
    w->useCrossCountry = 0;
    w->maxRoamLength = MaxRoam;
    home = w->buildingId;
    speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    b = &c->buildings[home];
    if (b->state != BuildingStateInUse || b->walkerId != id) w->state = WalkerStateDead;
    if (++w->animationFrame >= LawFrames) {
        w->animationFrame = 0;
        if (constable) c->lookForCriminals(c->userData, id);
    }
    id = *c->currentWalker;
    w = &c->walkers[id];
    switch (w->actionState) {
    case WalkerActionFighting:
        if (constable) c->playSound(c->userData, id, 10, 2);
        c->melee(c->userData, *c->currentWalker);
        break;
    case WalkerActionDying:
        c->corpseTick(c->userData, id);
        break;
    case LawWalkerActionCreated:
        w->isGhost = 1;
        w->animationFrame = 0;
        if (--w->waitTicks > 0) break;
        if (!ConstableHomeRoad(c, b)) {
            c->walkers[*c->currentWalker].state = WalkerStateDead;
            break;
        }
        id = *c->currentWalker;
        w = &c->walkers[id];
        w->actionState = LawWalkerActionEnterExit;
        w->destinationX = (int16_t)*c->resultX;
        w->destinationY = (int16_t)*c->resultY;
        ConstableCrossToDestination(c, id);
        break;
    case LawWalkerActionEnterExit:
        w->useCrossCountry = 1;
        w->isGhost = 1;
        if (c->moveCrossCountry(c->userData, id, 1) != 1) break;
        id = *c->currentWalker;
        w = &c->walkers[id];
        if (c->buildingGrid[w->gridOffset] == home) {
            w->state = WalkerStateDead;
            break;
        }
        w->actionState = LawWalkerActionRoaming;
        c->initRoaming(c->userData, id);
        c->walkers[*c->currentWalker].roamLength = 0;
        break;
    case LawWalkerActionRoaming:
        w->isGhost = 0;
        ++w->roamLength;
        if (w->roamLength >= w->maxRoamLength) {
            if (!ConstableHomeRoad(c, b)) {
                c->walkers[*c->currentWalker].state = WalkerStateDead;
            } else {
                w = &c->walkers[*c->currentWalker];
                w->actionState = LawWalkerActionReturning;
                w->destinationX = (int16_t)*c->resultX;
                w->destinationY = (int16_t)*c->resultY;
                c->removeRoute(c->userData, *c->currentWalker);
            }
            id = *c->currentWalker;
        }
        c->roamTicks(c->userData, id, 1);
        break;
    case LawWalkerActionReturning:
        c->moveTicks(c->userData, id, speed);
        id = *c->currentWalker;
        w = &c->walkers[id];
        if (ConstableBlocked(w)) break;
        if (w->direction == WalkerDirectionArrived) {
            w->actionState = LawWalkerActionEnterExit;
            w->destinationX = b->x;
            w->destinationY = b->y;
            ConstableCrossToDestination(c, id);
        }
        break;
    case LawWalkerActionChasing:
        w->terrainUsage = TerrainUsageAny;
        if (!c->targetLost(c->userData, id)) {
            const BuildingTypeRecord *h = &c->buildings[c->walkers[*c->currentWalker].buildingId];
            if (!c->roadWithin(c->userData, h->x, h->y, h->size, HomeRoadRadius)) {
                c->walkers[*c->currentWalker].state = WalkerStateDead;
            } else {
                w = &c->walkers[*c->currentWalker];
                w->actionState = LawWalkerActionReturning;
                w->destinationX = (int16_t)*c->resultX;
                w->destinationY = (int16_t)*c->resultY;
                c->removeRoute(c->userData, *c->currentWalker);
                c->walkers[*c->currentWalker].roamLength = 0;
            }
        }
        id = *c->currentWalker;
        c->moveTicks(c->userData, id, speed);
        id = *c->currentWalker;
        w = &c->walkers[id];
        if (ConstableBlocked(w)) break;
        if (w->direction == WalkerDirectionArrived) {
            const WalkerQueryRecord *t = &c->walkers[w->targetWalkerId];
            w->destinationX = t->x;
            w->destinationY = t->y;
            c->removeRoute(c->userData, id);
        }
        break;
    default:
        w->actionState = LawWalkerActionCreated;
        break;
    }
    w = &c->walkers[*c->currentWalker];
    if (w->actionState == WalkerActionFighting) direction = (int8_t)w->attackDirection;
    else if ((int8_t)w->direction >= 8) direction = (int8_t)w->previousDirection;
    else direction = (int8_t)w->direction;
    direction -= *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) { direction += 8; *c->imageDirection = direction; }
    if (w->actionState == WalkerActionFighting) {
        if (constable) {
            c->playSound(c->userData, *c->currentWalker, 10, 2);
            w = &c->walkers[*c->currentWalker];
        }
        frame = w->combatDelay;
        if (frame < 12) w->imageId = *attackImage + *c->imageDirection;
        else w->imageId = *attackImage + ((frame - 12) / 2) * 8 + *c->imageDirection;
    } else if (w->actionState == WalkerActionDying) {
        w->imageId = *deathImage + c->corpseOffsets[w->waitTicks / 2];
    } else {
        w->imageId = *walkImage + w->animationFrame * 8 + direction;
    }
}

void WalkerConstableActionLive(const ConstableLive *c)
{
    LocalLawWalkerAction(c, c->walkImage, c->deathImage, c->attackImage, 1);
}

void WalkerMagistrateActionLive(const MagistrateLive *c)
{
    LocalLawWalkerAction(&c->common, c->walkImage, c->deathImage, c->walkImage, 0);
}
