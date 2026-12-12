#include "pharaoh/walker/caravan_donkey_live.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,is_ghost)==0x65 &&
    offsetof(PharaohWalkerQueryRecord,leading_walker_id)==0x68 &&
    offsetof(PharaohWalkerQueryRecord,cart_image_id)==0x180, "caravan donkey walker fields");

enum { TerrainUsagePreferRoads = 3, AnimationFrames = 12, WalkerStateAlive = 1,
    WalkerStateDead = 2, Directions = 8 };

void pharaoh_walker_caravan_donkey_action_live(const PharaohCaravanDonkeyLive *c)
{
    int32_t id = *c->current_walker;
    const int32_t leader = c->walkers[id].leading_walker_id;
    const int32_t caravan = c->caravan_leader(c->user_data, id);
    PharaohWalkerQueryRecord *w;
    int32_t direction, caravan_action;
    id = *c->current_walker;
    w = &c->walkers[id];
    w->is_ghost = 0;
    w->terrain_usage = TerrainUsagePreferRoads;
    w->animation_frame = (uint8_t)(w->animation_frame + 1);
    if (w->animation_frame >= AnimationFrames) w->animation_frame = 0;
    w->cart_image_id = 0;
    if (leader <= 0) {
        w->state = WalkerStateDead;
    } else {
        const PharaohWalkerQueryRecord *l = &c->walkers[leader];
        if (l->action_state == WalkerActionDying || l->state != WalkerStateAlive ||
            (l->type != WalkerTypeTradeCaravan && l->type != WalkerTypeCaravanDonkey)) {
            w->state = WalkerStateDead;
        } else {
            caravan_action = c->walkers[caravan].action_state;
            if (caravan_action != WalkerActionOnFerry && caravan_action != WalkerActionWaitingForFerry) {
                c->follow(c->user_data, id, w->leading_walker_id, 1);
                id = *c->current_walker;
            }
        }
    }
    /* The leader id is read before the checks, as natively, even when not positive. */
    if (c->walkers[leader].is_ghost != 0) c->walkers[id].is_ghost = 1;
    w = &c->walkers[id];
    direction = (int8_t)w->direction >= Directions ? (int8_t)w->previous_direction :
        (int8_t)w->direction;
    direction -= *c->orientation;
    if (direction < 0) direction += Directions;
    *c->image_direction = direction;
    caravan_action = c->walkers[caravan].action_state;
    if (caravan_action == WalkerActionOnFerry) {
        w->image_id = 0;
        return;
    }
    if (caravan_action == WalkerActionWaitingForFerry) w->animation_frame = 0;
    if (w->state == WalkerStateDead)
        w->image_id = c->corpse_offsets[w->wait_ticks / 2] + *c->corpse_image;
    else
        w->image_id = *c->walk_image + w->animation_frame * 8 + direction;
    w->is_ghost = 0;
}
