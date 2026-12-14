#include "walker/TowerSentryLive.h"
#include "walker/WalkerActionIds.h"
#include <stddef.h>
#include "scenario/PlayerRecord.h"
#include "building/BuildingStateIds.h"
#include "walker/TerrainUsageIds.h"
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(WalkerQueryRecord,type)==0x0A &&
    offsetof(WalkerQueryRecord,previousDirection)==0x12 &&
    offsetof(WalkerQueryRecord,attackDirection)==0x13 &&
    offsetof(WalkerQueryRecord,gridOffset)==0x20 &&
    offsetof(WalkerQueryRecord,destinationX)==0x24 &&
    offsetof(WalkerQueryRecord,sourceX)==0x2C &&
    offsetof(WalkerQueryRecord,criminalTargetId)==0x5E &&
    offsetof(WalkerQueryRecord,combatDelay)==0x6A, "tower sentry walker fields");
_Static_assert(offsetof(BuildingTypeRecord,subtype)==0x12 &&
    offsetof(BuildingTypeRecord,walkerId)==0x2A &&
    sizeof(WalkerTypeProperties)==56, "tower sentry building fields");

enum {
    BlockedTerrain = 0x10004, 
     RoamLength = 800, AnimationFrames = 12, Directions = 8,
      SecurityBreachTicks = 10,
    DirectionArrived = 8,
    DirectionReroute = 9, DirectionLost = 10, DirectionFighting = 11,
    FightImages = 0xC0, DeathImages = 0xF0, AlertImages = 0x60
};

static int LostOrArrived(int32_t direction)
{
    return direction == DirectionArrived || direction == DirectionReroute ||
        direction == DirectionLost;
}

void WalkerTowerSentryActionLive(const TowerSentryLive *c)
{
    int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = &c->walkers[id];
    const BuildingTypeRecord *b;
    int32_t speed, direction, image;
    if ((c->terrain[w->gridOffset] & BlockedTerrain) == BlockedTerrain) {
        c->setDead(c->userData, id);
        return;
    }
    speed = c->properties[w->type].speed;
    w->terrainUsage = TerrainUsageAny;
    w->useCrossCountry = 0;
    w->maxRoamLength = RoamLength;
    b = &c->buildings[w->buildingId];
    if (b->state != BuildingStateInUse || b->walkerId != id) w->state = WalkerStateDead;
    w->animationFrame = (uint8_t)(w->animationFrame + 1);
    if (w->animationFrame >= AnimationFrames) w->animationFrame = 0;
    switch (w->actionState) {
    case WalkerActionFighting:
        c->melee(c->userData, id);
        break;
    case WalkerActionDying:
        c->wait(c->userData, id);
        break;
    case IndigenousNativeActionGoingToAlert: {
        ScenarioPlayerRuntime *player =
            (ScenarioPlayerRuntime *)(void *)c->players + *c->currentPlayer;
        w->terrainUsage = TerrainUsageAttack;
        player->lawBreach = SecurityBreachTicks;
        ++player->attackingNatives;
        c->move(c->userData, id, speed);
        w = &c->walkers[*c->currentWalker];
        if (LostOrArrived((int8_t)w->direction)) w->actionState = IndigenousNativeActionAtRest;
        break;
    }
    case IndigenousNativeActionAtRest:
        w->animationFrame = 0;
        w->waitTicks = (int16_t)(w->waitTicks + 1);
        if (w->waitTicks > (id & 3) + 10) {
            int32_t post = b->subtype;
            const ScenarioPlayerRuntime *player = (const ScenarioPlayerRuntime *)(const void *)c->players + *c->currentPlayer;
            w->waitTicks = 0;
            if (player->nativesRestless != 0) {
                w->actionState = IndigenousNativeActionGoingToAlert;
                w->destinationX = c->alertPoint[0];
                w->destinationY = c->alertPoint[1];
                w->criminalTargetId = c->alertPoint[2];
            } else if (c->findFreeTile(c->userData, c->buildings[post].x,
                           c->buildings[post].y, c->buildings[post].size) != 0) {
                w = &c->walkers[*c->currentWalker];
                w->actionState = IndigenousNativeActionGoingToPost;
                w->destinationX = (int16_t)*c->freeTileX;
                w->destinationY = (int16_t)*c->freeTileY;
            }
            c->detach(c->userData, *c->currentWalker);
        }
        break;
    case IndigenousNativeActionGoingToPost:
        c->move(c->userData, id, speed);
        w = &c->walkers[*c->currentWalker];
        if (w->direction == DirectionReroute || w->direction == DirectionLost) {
            w->state = WalkerStateDead;
        } else if (w->direction == DirectionArrived) {
            w->actionState = IndigenousNativeActionReturning;
            w->destinationX = w->sourceX;
            w->destinationY = w->sourceY;
        }
        break;
    case IndigenousNativeActionReturning:
        c->move(c->userData, id, speed);
        w = &c->walkers[*c->currentWalker];
        if (LostOrArrived((int8_t)w->direction)) w->state = WalkerStateDead;
        break;
    default:
        w->actionState = IndigenousNativeActionAtRest;
        break;
    }
    w = &c->walkers[*c->currentWalker];
    if (w->actionState == WalkerActionFighting || w->direction == DirectionFighting)
        direction = (int8_t)w->attackDirection;
    else if ((int8_t)w->direction >= Directions)
        direction = (int8_t)w->previousDirection;
    else
        direction = (int8_t)w->direction;
    direction -= *c->orientation;
    if (direction < 0) direction += Directions;
    *c->imageDirection = direction;
    if (w->actionState == WalkerActionFighting) {
        image = direction + FightImages;
        if (w->combatDelay >= AnimationFrames) image += (w->combatDelay - AnimationFrames) / 2 * 8;
    } else if (w->actionState == WalkerActionDying) {
        image = c->corpseOffsets[w->waitTicks / 2] + DeathImages;
    } else if (w->direction == DirectionFighting) {
        image = direction + (w->animationFrame >> 1) * 8 + FightImages;
    } else if (w->actionState == IndigenousNativeActionGoingToAlert) {
        image = direction + w->animationFrame * 8 + AlertImages;
    } else {
        image = direction + w->animationFrame * 8;
    }
    w->imageId = image + *c->sentryImage;
}
