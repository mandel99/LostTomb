#include "pharaoh/walker/sled_puller_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,leading_walker_id)==0x68 && offsetof(PharaohWalkerQueryRecord,resource_id)==0x0b,
    "sled puller fields");

enum { LeaderSled = 0x55, LeaderOverseer = 0x60, SledWaiting = 6, SledUnloading = 0x1d,
    WalkerStateDead = 2 };

static int32_t sled_leader_keeps_puller(const PharaohWalkerQueryRecord *leader)
{
    if (leader->type == LeaderSled) {
        switch (leader->action_state) {
        case LaborerActionHaulingToPyramid: case LaborerActionWaitingForTeam:
        case LaborerActionWaitingForMason: case LaborerActionOnPyramidRamp:
        case LaborerActionTravellingOnPyramid: case LaborerActionHaulingToSunTemple:
        case LaborerActionHaulingToCaesareum: case LaborerActionHaulingToLighthouse:
        case LaborerActionHaulingToLibrary: case LaborerActionHaulingToMausoleum:
        case LaborerActionResting: case WalkerActionWaitingForFerry: case WalkerActionOnFerry:
            return 1;
        default:
            return 0;
        }
    }
    return leader->type == LeaderOverseer && leader->action_state == SledActionFollowing;
}

void pharaoh_walker_sled_puller_action_live(const PharaohSledPullerLive *c)
{
    int32_t position = 0, sled, id, direction;
    PharaohWalkerQueryRecord *w, *s;
    sled = c->sled_of_puller(c->user_data, *c->current_walker, &position);
    id = *c->current_walker;
    w = &c->walkers[id];
    if (w->action_state == SledActionFollowing) {
        int32_t leader;
        w->is_ghost = 0;
        w->use_cross_country = 0;
        leader = w->leading_walker_id;
        if (sled_leader_keeps_puller(&c->walkers[leader])) {
            s = &c->walkers[sled];
            if (s->action_state != SledWaiting) {
                int32_t gap = 7;
                if (s->action_state == SledUnloading) {
                    gap = position * 7 - s->wait_ticks;
                    if (gap < 1) gap = 1;
                    else if (gap > 7) gap = 7;
                }
                c->follow_closely(c->user_data, id, leader, 1, gap);
                id = *c->current_walker;
            }
            goto image;
        }
    }
    w->state = WalkerStateDead;
image:
    if (c->walkers[sled].action_state == SledWaiting) c->walkers[id].is_ghost = 1;
    w = &c->walkers[id];
    direction = (int8_t)w->direction - *c->orientation;
    if (direction < 0) direction += 8;
    w->image_id = (w->resource_id ? *c->pull_image : *c->walk_image) + w->animation_frame * 8 + direction;
}
