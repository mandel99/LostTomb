#include "pharaoh/walker/mummy_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,combat_value_090)==0x90 && offsetof(PharaohWalkerQueryRecord,reserved_013)==0x13,
    "mummy fields");

enum { MummyFrames = 24, MummyType = 0x6d,
    WalkerStateAlive = 1, WalkerStateDead = 2, WalkerCount = 2000 };

static void mummy_attack(const PharaohMummyLive *c, int32_t id)
{
    const PharaohWalkerQueryRecord *target = &c->walkers[c->walkers[id].combat_value_090];
    int32_t alive = 0, i, spawned;
    if (target->state == WalkerStateAlive && target->action_state != WalkerActionDying) return;
    for (i = 1; i < WalkerCount; ++i)
        if (c->walkers[i].state && c->walkers[i].type == MummyType) ++alive;
    if (alive >= *c->mummy_limit) return;
    spawned = c->create(c->user_data, *c->current_player, MummyType, target->x, target->y, 0);
    c->walkers[spawned].building_id = c->walkers[*c->current_walker].building_id;
    c->walkers[spawned].action_state = MummyActionRoaming;
    pharaoh_random_generator_advance(&c->random);
    c->walkers[spawned].wait_ticks = (int16_t)((int32_t)c->random.values->random_1_15_bit % 50 + 25);
    c->init_roaming(c->user_data, spawned);
    c->walkers[spawned].roam_length = 0;
}

void pharaoh_walker_mummy_action_live(const PharaohMummyLive *c)
{
    int32_t id = *c->current_walker, direction, frame;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    w->terrain_usage = 6;
    w->cart_image_id = 0;
    if (++w->animation_frame >= MummyFrames) w->animation_frame = 0;
    if (w->action_state == WalkerActionDying) {
        c->corpse_tick(c->user_data, id);
    } else if (w->action_state == WalkerActionFighting) {
        mummy_attack(c, id);
        c->melee(c->user_data, id);
    } else if (w->action_state == MummyActionRoaming) {
        w->is_ghost = 0;
        ++w->roam_length;
        if (w->roam_length >= w->max_roam_length && !c->road_within(c->user_data, w->x, w->y, 1, 6))
            c->walkers[*c->current_walker].state = WalkerStateDead;
        id = *c->current_walker;
        if (c->walkers[id].animation_frame % 2 == 0) c->roam_ticks(c->user_data, id, 1);
    }
    w = &c->walkers[*c->current_walker];
    direction = (int8_t)w->direction - *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) { direction += 8; *c->image_direction = direction; }
    switch (w->action_state) {
    case WalkerActionDying:
        frame = w->wait_ticks >= 16 ? 7 : w->wait_ticks / 2;
        w->image_id = *c->death_image + frame * 8 + direction;
        break;
    case WalkerActionFighting:
        direction = (int8_t)w->reserved_013 - *c->orientation;
        *c->image_direction = direction;
        w->image_id = *c->attack_image + (w->animation_frame >> 1) * 8 + direction;
        break;
    case MummyActionRoaming:
        w->image_id = *c->walk_image + (w->animation_frame >> 1) * 8 + direction;
        break;
    default:
        break;
    }
}
