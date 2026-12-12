#include "pharaoh/walker/projectile_target_live.h"
#include <stddef.h>
#include "pharaoh/walker/walker_state_ids.h"
_Static_assert(offsetof(PharaohWalkerQueryRecord, x)==0x14 &&
    offsetof(PharaohWalkerQueryRecord, y)==0x16 &&
    sizeof(PharaohWalkerQueryRecord)==0x184, "walker layout");
/* 0x0049A0D4: native switch selector, extracted verbatim. */
static const uint8_t target_case[110] = {
    0, 4, 4, 4, 4, 4, 0, 4, 4, 4, 4, 1, 1, 1, 0, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 0, 0, 4, 4, 4, 0, 1, 0, 0, 0, 4, 4,
    4, 4, 4, 4, 4, 4, 0, 0, 0, 4, 0, 0, 0, 0, 1, 0,
    4, 0, 4, 0, 0, 4, 0, 0, 4, 4, 4, 4, 4, 2, 3, 4,
    4, 4, 0, 0, 0, 4, 0, 4, 4, 4, 4, 4, 0, 0, 4, 0,
    4, 0, 4, 0, 0, 0, 0, 0, 0, 4, 4, 4, 4, 0,
 };
/* 0x00499E50 */
int32_t pharaoh_walker_select_projectile_target(const PharaohProjectileTargetLive *c,
    int32_t walker_id, int32_t maximum_distance)
{
    const int allow_civilian = c->players[*c->current_player].soldiers < 4;
    *c->distance_limit = maximum_distance;
    const int32_t x = c->walkers[walker_id].x, y = c->walkers[walker_id].y;
    int32_t best = 0, priority = 0;
    for (int32_t i=1; i<PHARAOH_WALKER_RECORD_COUNT; ++i) {
        const PharaohWalkerQueryRecord *w = &c->walkers[i];
        if (w->state != WalkerStateAlive || ((const uint8_t *)w)[0x38] == 4) continue;
        const uint8_t branch = w->type < 110 ? target_case[w->type] : 4;
        int32_t rank;
        switch (branch) {
        case 0: continue;
        case 1: rank=50; break;
        case 2: rank=((const uint8_t *)w)[0x130] ? 40 : 20; break;
        case 3: rank=30; break;
        default: if (!allow_civilian) continue; rank=10; break;
        }
        const int32_t tx=w->x, ty=w->y;
        const int32_t dx=x>tx ? x-tx : tx-x;
        const int32_t dy=y>ty ? y-ty : ty-y;
        *c->distance_dx=dx;
        *c->distance_dy=dy;
        const int32_t dist=(dx>dy?dx:dy)+(rank==10?5:0);
        /* Both improvements must be strict: a closer equal-priority target loses. */
        if (rank>priority && dist<*c->distance_limit &&
            pharaoh_walker_projectile_path_clear(c->path,x,y,tx,ty)!=0) {
            *c->distance_limit=dist;
            best=i; priority=rank;
        }
    }
    if (best) {
        *c->result_y=c->walkers[best].y;
        *c->result_x=c->walkers[best].x;
    }
    return best;
}
