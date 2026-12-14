#include "walker/BirdLive.h"
#include "building/BuildingTypeIds.h"
#include "walker/WalkerActionIds.h"
#include "military/ArmyUpdate.h"
#include "scenario/PlayerRecord.h"
#include <string.h>
#include "walker/TerrainUsageIds.h"
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"

enum {   
    FlyGroup = 153, DeathGroup = 154 /* 0x00F5607C, 0x00F56084 */ };

static WalkerQueryRecord *Current(const BirdLive *c)
{
    return &c->walkers[*c->currentWalker];
}

static int32_t *FrameLimit(WalkerQueryRecord *w) { return &w->framesPerImage; }
static int32_t *FrameTick(WalkerQueryRecord *w) { return &w->frameTick; }
static int32_t *HunterBuilding(WalkerQueryRecord *w) { return &w->hunterBuildingId; }

static void Graze(const BirdLive *c, WalkerQueryRecord *w, int32_t herd)
{
    const ArmyFormation *f = (const ArmyFormation *)(const void *)c->formations + herd;
    int16_t x, y;
    int32_t spot;

    if (--w->waitTicks > 0) return;
    RandomGeneratorAdvance(&c->random);
    x = f->homeX;
    y = f->homeY;
    spot = c->findSpot(c->userData, x, y, (int32_t)(c->random.values->random1_15Bit & 15u), w->x, w->y, 1);
    w = Current(c);
    if (spot >= 0 && spot < 16) {
        w->destinationX = (int16_t)(c->spotOffsets[spot][0] + x);
        w->destinationY = (int16_t)(c->spotOffsets[spot][1] + y);
        w->actionState = AnimalActionMovingAlt;
    } else {
        w->waitTicks = 100;
    }
}

static void Fly(const BirdLive *c, int32_t speed)
{
    WalkerQueryRecord *w;
    c->move(c->userData, *c->currentWalker, speed);
    w = Current(c);
    if (w->direction == WalkerDirectionReroute) {
        c->detachSlot(c->userData, *c->currentWalker);
    } else if (w->direction == WalkerDirectionLost) {
        w->state = WalkerStateDead;
    } else if (w->direction == WalkerDirectionArrived) {
        RandomGeneratorAdvance(&c->random);
        w->direction = w->previousDirection;
        w->actionState = AnimalActionResting;
        w->waitTicks = (int16_t)(c->random.values->random1_15Bit % 150u + 150u);
    }
}

static void Flee(const BirdLive *c, int32_t speed)
{
    WalkerQueryRecord *w;
    c->move(c->userData, *c->currentWalker, speed * 2);
    w = Current(c);
    if (w->direction == WalkerDirectionReroute) {
        c->detachSlot(c->userData, *c->currentWalker);
    } else if (w->direction == WalkerDirectionLost || w->direction == WalkerDirectionArrived) {
        w->direction = w->previousDirection;
        w->actionState = AnimalActionAlert;
    }
}

void WalkerBirdActionLive(const BirdLive *c)
{
    WalkerQueryRecord *w = Current(c);
    const int32_t speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    const BuildingTypeRecord *lodge;
    int16_t *animals;
    uint16_t count;
    int32_t herd, direction;

    ++*FrameTick(w);
    lodge = &c->buildings[*HunterBuilding(w)];
    if (lodge->buildingType != HuntingLodge || lodge->assignedWalkerCount == 0 ||
        lodge->state != BuildingStateInUse || lodge->numWorkers == 0) *HunterBuilding(w) = 0;
    if (*FrameTick(w) >= *FrameLimit(w)) {
        *FrameTick(w) = 0;
        ++w->animationFrame;
    }
    w->terrainUsage = TerrainUsageAnimal;
    animals = &((ScenarioPlayerRuntime *)(void *)c->players + *c->currentPlayer)->animalCount;
    count = (uint16_t)*animals;
    ++count;
    *animals = (int16_t)count;
    w->useCrossCountry = 0;
    w->isGhost = 0;
    herd = w->herdTargetId;
    if (++w->animationFrame >= 50) w->animationFrame = 0;
    switch (w->actionState) {
    case WalkerActionDying: c->corpseTick(c->userData, *c->currentWalker); break;
    case WalkerActionFighting: c->melee(c->userData, *c->currentWalker); break;
    case AnimalActionIdle:
    case AnimalActionResting: Graze(c, w, herd); break;
    case AnimalActionMoving:
    case AnimalActionMovingAlt: Fly(c, speed); break;
    case AnimalActionKilled:
        if (w->waitTicks == 0) c->die(c->userData, *c->currentWalker);
        w = Current(c);
        if (++w->waitTicks > 500) w->actionState = WalkerActionDying;
        break;
    case AnimalActionAlert:
    case AnimalActionAlertAlt: c->react(c->userData, *c->currentWalker); break;
    case AnimalActionFleeing:
    case AnimalActionFleeingAlt: Flee(c, speed); break;
    case AnimalActionHidden:
        if (--w->waitTicks <= 0) {
            *FrameTick(w) = 0;
            *FrameLimit(w) = 8;
            w->actionState = AnimalActionIdle;
        }
        w->imageId = 0;
        return;
    default: w->actionState = AnimalActionIdle; break;
    }
    w = Current(c);
    direction = (int8_t)w->direction - *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) {
        direction += 8;
        *c->imageDirection = direction;
    }
    if (w->actionState == WalkerActionDying || w->actionState == AnimalActionKilled)
        w->imageId = w->waitTicks >= 25 ? 0 : c->imageGroups[DeathGroup][0] + w->waitTicks;
    else
        w->imageId = c->imageGroups[FlyGroup][0] + w->animationFrame / 2;
}
