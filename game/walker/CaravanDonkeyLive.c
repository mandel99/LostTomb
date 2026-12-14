#include "walker/CaravanDonkeyLive.h"
#include "walker/WalkerTypeIds.h"
#include "walker/WalkerMotionIds.h"
#include <stddef.h>
#include "walker/TerrainUsageIds.h"
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(WalkerQueryRecord,isGhost)==0x65 &&
    offsetof(WalkerQueryRecord,leadingWalkerId)==0x68 &&
    offsetof(WalkerQueryRecord,cartImageId)==0x180, "caravan donkey walker fields");

enum {  AnimationFrames = 12, 
     Directions = 8 };

void WalkerCaravanDonkeyActionLive(const CaravanDonkeyLive *c)
{
    int32_t id = *c->currentWalker;
    const int32_t leader = c->walkers[id].leadingWalkerId;
    const int32_t caravan = c->caravanLeader(c->userData, id);
    WalkerQueryRecord *w;
    int32_t direction, caravanAction;
    id = *c->currentWalker;
    w = &c->walkers[id];
    w->isGhost = 0;
    w->terrainUsage = TerrainUsagePreferRoads;
    w->animationFrame = (uint8_t)(w->animationFrame + 1);
    if (w->animationFrame >= AnimationFrames) w->animationFrame = 0;
    w->cartImageId = 0;
    if (leader <= 0) {
        w->state = WalkerStateDead;
    } else {
        const WalkerQueryRecord *l = &c->walkers[leader];
        if (l->actionState == WalkerActionDying || l->state != WalkerStateAlive ||
            (l->type != TradeCaravan && l->type != CaravanDonkey)) {
            w->state = WalkerStateDead;
        } else {
            caravanAction = c->walkers[caravan].actionState;
            if (caravanAction != WalkerActionOnFerry && caravanAction != WalkerActionWaitingForFerry) {
                c->follow(c->userData, id, w->leadingWalkerId, 1);
                id = *c->currentWalker;
            }
        }
    }
    /* The leader id is read before the checks, as natively, even when not positive. */
    if (c->walkers[leader].isGhost != 0) c->walkers[id].isGhost = 1;
    w = &c->walkers[id];
    direction = (int8_t)w->direction >= Directions ? (int8_t)w->previousDirection :
        (int8_t)w->direction;
    direction -= *c->orientation;
    if (direction < 0) direction += Directions;
    *c->imageDirection = direction;
    caravanAction = c->walkers[caravan].actionState;
    if (caravanAction == WalkerActionOnFerry) {
        w->imageId = 0;
        return;
    }
    if (caravanAction == WalkerActionWaitingForFerry) w->animationFrame = 0;
    if (w->state == WalkerStateDead)
        w->imageId = c->corpseOffsets[w->waitTicks / 2] + *c->corpseImage;
    else
        w->imageId = *c->walkImage + w->animationFrame * 8 + direction;
    w->isGhost = 0;
}
