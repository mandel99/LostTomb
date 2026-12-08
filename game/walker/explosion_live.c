#include "pharaoh/walker/explosion_live.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,use_cross_country)==0x0c &&
    offsetof(PharaohWalkerQueryRecord,state)==0x0e &&
    offsetof(PharaohWalkerQueryRecord,progress_on_tile)==0x39 &&
    offsetof(PharaohWalkerQueryRecord,cross_country_setup.reserved_059)==0x59 &&
    offsetof(PharaohWalkerQueryRecord,transport_order_15c)==0x15c,
    "explosion walker fields");

enum {
    LargeCloudGroup = 0x24d, LargeCloudFrames = 20,
    SmallCloudGroup = 0x246, SmallCloudFrames = 15, SmallCloudTicks = 3,
    WalkerStateDead = 2
};

/* Complete C translation of Pharaoh.exe 0x0048C200. */
void pharaoh_walker_explosion_action_live(const PharaohExplosionLive *c)
{
    int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    int32_t group, frames, ticks;
    w->use_cross_country = 1;
    if (w->transport_order_15c != 0) {
        group = LargeCloudGroup;
        frames = LargeCloudFrames;
        ticks = (id & 1) + 1;
    } else {
        group = SmallCloudGroup;
        frames = SmallCloudFrames;
        ticks = SmallCloudTicks;
    }
    w->progress_on_tile = (int8_t)(w->progress_on_tile + 1);
    if (w->progress_on_tile >= ticks * frames) w->state = WalkerStateDead;
    (void)c->move_cross_country(c->user_data, id, w->cross_country_setup.reserved_059);
    id = *c->current_walker;
    w = &c->walkers[id];
    w->image_id = w->progress_on_tile / ticks + c->image_groups[group * 2];
}
