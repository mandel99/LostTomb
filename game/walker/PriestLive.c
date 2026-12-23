#include "walker/PriestLive.h"
#include "walker/WalkerActionIds.h"
#include <stddef.h>
#include <string.h>
#include "religion/GodIds.h"
#include "building/BuildingStateIds.h"
#include "walker/TerrainUsageIds.h"
#include "walker/WalkerStateIds.h"

enum {  RoamLength = 384,  
    AnimationFrames = 12,
    Directions = 8 };
_Static_assert(offsetof(BuildingRecord, templePriestBlocked) == 0x4a, "temple priest gate");

/* Walk and corpse image groups per god index (jump table 0x00494190). */
static const int16_t priestGroups[5][2] = {
    {0xEC, 0xED}, {0xF9, 0xFA}, {0xE2, 0xE3}, {0xE8, 0xE9}, {0xF7, 0xF8}};

void WalkerPriestActionLive(const PriestLive *c)
{
    int32_t id = *c->currentWalker;
    WalkerRecord *w = &c->walkers[id];
    const int32_t temple = w->buildingId;
    const BuildingRecord *b = &c->buildings[temple];
    int16_t blocked;
    int32_t direction, god, walk, corpse;
    w->terrainUsage = TerrainUsageRoads;
    w->useCrossCountry = 0;
    w->maxRoamLength = RoamLength;
    blocked = b->templePriestBlocked;
    if (b->state != BuildingStateInUse || blocked != 0 || b->walkerId != id) {
        w->state = WalkerStateDead;
        return;
    }
    w->animationFrame = (uint8_t)(w->animationFrame + 1);
    if (w->animationFrame >= AnimationFrames) w->animationFrame = 0;
    if (w->actionState == ServiceRoamerActionStarting) {
        w->actionState = ServiceRoamerActionRoaming;
    } else {
        c->roam(c->userData);
        id = *c->currentWalker;
    }
    w = &c->walkers[id];
    direction = (int8_t)w->direction - *c->orientation;
    if (direction < 0) direction += Directions;
    *c->imageDirection = direction;
    god = c->godIndex(c->userData, temple);
    if ((uint32_t)god > Bast) god = Osiris;
    walk = priestGroups[god][0];
    corpse = priestGroups[god][1];
    w = &c->walkers[*c->currentWalker];
    if (w->actionState == WalkerActionDying)
        w->imageId = c->corpseOffsets[w->waitTicks / 2] + c->imageGroups[corpse * 2];
    else
        w->imageId = c->imageGroups[walk * 2] + w->animationFrame * 8 + *c->imageDirection;
}
