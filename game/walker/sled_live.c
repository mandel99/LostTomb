#include "pharaoh/walker/sled_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/commerce/resource_ids.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,monument_from_position)==0x4c && offsetof(PharaohWalkerQueryRecord,monument_to_position)==0x50 &&
    offsetof(PharaohWalkerQueryRecord,monument_action_120)==0x120 && offsetof(PharaohWalkerQueryRecord,resource_id)==0x0b,"sled fields");

enum { LeaderSled = 0x55, LeaderOverseer = 0x60, SledWaiting = 6, SledUnloading = 0x1d,
    WalkerStateDead = 2 };

static int32_t sled_leader_keeps_sled(const PharaohWalkerQueryRecord *leader)
{
    if (leader->type == LeaderSled) {
        switch (leader->action_state) {
        case LaborerActionHaulingToPyramid: case LaborerActionWaitingForTeam:
        case LaborerActionWaitingForMason: case LaborerActionOnPyramidRamp:
        case LaborerActionTravellingOnPyramid: case LaborerActionHaulingToSunTemple:
        case LaborerActionHaulingToCaesareum: case LaborerActionHaulingToLighthouse:
        case LaborerActionHaulingToLibrary: case LaborerActionHaulingToMausoleum:
        case LaborerActionResting: case LaborerActionHaulingToTomb:
        case WalkerActionWaitingForFerry: case WalkerActionOnFerry:
            return 1;
        default:
            return 0;
        }
    }
    return leader->type == LeaderOverseer && leader->action_state == SledActionFollowing;
}

static int32_t sled_image_group(const PharaohWalkerQueryRecord *w)
{
    int32_t moving = w->monument_action_120 != 0 && w->monument_from_position < w->monument_to_position;
    switch (w->resource_id) {
    case ResourcePlainStone: return moving ? 0xd5 : 0xce;
    case ResourceLimestone: return moving ? 0xd6 : 0xcf;
    case ResourceGranite: return moving ? 0xd7 : 0xd0;
    case ResourceCopper: return moving ? 0xda : 0x2ae;
    case ResourceSandstone: return moving ? 0xd9 : 0xd2;
    case ResourceLamps: return moving ? 0xda : 0x2ba;
    case ResourceMarble: return moving ? 0xd8 : 0xd1;
    default: return moving ? 0xda : 0xd3;
    }
}

void pharaoh_walker_sled_action_live(const PharaohSledLive *c)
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
        if (sled_leader_keeps_sled(&c->walkers[leader])) {
            s = &c->walkers[sled];
            if (s->action_state != SledWaiting) {
                int32_t gap = 12;
                if (s->action_state == SledUnloading) {
                    gap = position * 7 - s->wait_ticks + 5;
                    if (gap < 1) gap = 1;
                    else if (gap > 12) gap = 12;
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
    w->image_id = c->image_groups[sled_image_group(w) * 2] + direction;
}
