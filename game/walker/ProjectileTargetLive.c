#include "walker/ProjectileTargetLive.h"
#include <stddef.h>
#include "walker/WalkerStateIds.h"
#include "walker/WalkerMotionIds.h"
_Static_assert(offsetof(WalkerRecord, x)==0x14 &&
    offsetof(WalkerRecord, y)==0x16 &&
    offsetof(WalkerRecord, actionState)==0x38 &&
    offsetof(WalkerRecord, hasLegionAboard)==0x130 &&
    sizeof(WalkerRecord)==0x184, "walker layout");
/* 0x0049A0D4: native switch selector, extracted verbatim. */
static const uint8_t targetCase[110] = {
    0, 4, 4, 4, 4, 4, 0, 4, 4, 4, 4, 1, 1, 1, 0, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 0, 0, 4, 4, 4, 0, 1, 0, 0, 0, 4, 4,
    4, 4, 4, 4, 4, 4, 0, 0, 0, 4, 0, 0, 0, 0, 1, 0,
    4, 0, 4, 0, 0, 4, 0, 0, 4, 4, 4, 4, 4, 2, 3, 4,
    4, 4, 0, 0, 0, 4, 0, 4, 4, 4, 4, 4, 0, 0, 4, 0,
    4, 0, 4, 0, 0, 0, 0, 0, 0, 4, 4, 4, 4, 0,
 };
/* 0x00499E50 */
int32_t WalkerSelectProjectileTarget(const ProjectileTargetLive *c,
    int32_t walkerId, int32_t maximumDistance)
{
    const int allowCivilian = c->players[*c->currentPlayer].soldiers < 4;
    *c->distanceLimit = maximumDistance;
    const int32_t x = c->walkers[walkerId].x, y = c->walkers[walkerId].y;
    int32_t best = 0, priority = 0;
    for (int32_t i=1; i<WalkerRecordCount; ++i) {
        const WalkerRecord *w = &c->walkers[i];
        if (w->state != WalkerStateAlive || w->actionState == WalkerActionDying) continue;
        const uint8_t branch = w->type < 110 ? targetCase[w->type] : 4;
        int32_t rank;
        switch (branch) {
        case 0: continue;
        case 1: rank=50; break;
        case 2: rank=w->hasLegionAboard ? 40 : 20; break;
        case 3: rank=30; break;
        default: if (!allowCivilian) continue; rank=10; break;
        }
        const int32_t tx=w->x, ty=w->y;
        const int32_t dx=x>tx ? x-tx : tx-x;
        const int32_t dy=y>ty ? y-ty : ty-y;
        *c->distanceDx=dx;
        *c->distanceDy=dy;
        const int32_t dist=(dx>dy?dx:dy)+(rank==10?5:0);
        /* Both improvements must be strict: a closer equal-priority target loses. */
        if (rank>priority && dist<*c->distanceLimit &&
            WalkerProjectilePathClear(c->path,x,y,tx,ty)!=0) {
            *c->distanceLimit=dist;
            best=i; priority=rank;
        }
    }
    if (best) {
        *c->resultY=c->walkers[best].y;
        *c->resultX=c->walkers[best].x;
    }
    return best;
}
