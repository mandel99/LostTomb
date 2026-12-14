#include "walker/MummyLive.h"
#include "walker/WalkerActionIds.h"
#include <stddef.h>
#include "walker/TerrainUsageIds.h"
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(WalkerQueryRecord,combatValue090)==0x90 && offsetof(WalkerQueryRecord,reserved013)==0x13,
    "mummy fields");

enum { MummyFrames = 24, MummyType = 0x6d,
      WalkerCount = 2000 };

static void MummyAttack(const MummyLive *c, int32_t id)
{
    const WalkerQueryRecord *target = &c->walkers[c->walkers[id].combatValue090];
    int32_t alive = 0, i, spawned;
    if (target->state == WalkerStateAlive && target->actionState != WalkerActionDying) return;
    for (i = 1; i < WalkerCount; ++i)
        if (c->walkers[i].state && c->walkers[i].type == MummyType) ++alive;
    if (alive >= *c->mummyLimit) return;
    spawned = c->create(c->userData, *c->currentPlayer, MummyType, target->x, target->y, 0);
    c->walkers[spawned].buildingId = c->walkers[*c->currentWalker].buildingId;
    c->walkers[spawned].actionState = MummyActionRoaming;
    RandomGeneratorAdvance(&c->random);
    c->walkers[spawned].waitTicks = (int16_t)((int32_t)c->random.values->random1_15Bit % 50 + 25);
    c->initRoaming(c->userData, spawned);
    c->walkers[spawned].roamLength = 0;
}

void WalkerMummyActionLive(const MummyLive *c)
{
    int32_t id = *c->currentWalker, direction, frame;
    WalkerQueryRecord *w = &c->walkers[id];
    w->terrainUsage = TerrainUsageOpenTerrain;
    w->cartImageId = 0;
    if (++w->animationFrame >= MummyFrames) w->animationFrame = 0;
    if (w->actionState == WalkerActionDying) {
        c->corpseTick(c->userData, id);
    } else if (w->actionState == WalkerActionFighting) {
        MummyAttack(c, id);
        c->melee(c->userData, id);
    } else if (w->actionState == MummyActionRoaming) {
        w->isGhost = 0;
        ++w->roamLength;
        if (w->roamLength >= w->maxRoamLength && !c->roadWithin(c->userData, w->x, w->y, 1, 6))
            c->walkers[*c->currentWalker].state = WalkerStateDead;
        id = *c->currentWalker;
        if (c->walkers[id].animationFrame % 2 == 0) c->roamTicks(c->userData, id, 1);
    }
    w = &c->walkers[*c->currentWalker];
    direction = (int8_t)w->direction - *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) { direction += 8; *c->imageDirection = direction; }
    switch (w->actionState) {
    case WalkerActionDying:
        frame = w->waitTicks >= 16 ? 7 : w->waitTicks / 2;
        w->imageId = *c->deathImage + frame * 8 + direction;
        break;
    case WalkerActionFighting:
        direction = (int8_t)w->reserved013 - *c->orientation;
        *c->imageDirection = direction;
        w->imageId = *c->attackImage + (w->animationFrame >> 1) * 8 + direction;
        break;
    case MummyActionRoaming:
        w->imageId = *c->walkImage + (w->animationFrame >> 1) * 8 + direction;
        break;
    default:
        break;
    }
}
