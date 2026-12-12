#include "pharaoh/walker/law_walkers_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohBuildingTypeRecord,walker_id)==0x2a && offsetof(PharaohWalkerQueryRecord,target_walker_id)==0x82,
    "law walker fields");

enum { LawFrames = 12, MaxRoam = 0x280, HomeRoadRadius = 2, WalkerStateDead = 2, BuildingInUse = 1 };

static int32_t constable_home_road(const PharaohConstableLive *c, const PharaohBuildingTypeRecord *b)
{
    return c->road_within(c->user_data, b->x, b->y, b->size, HomeRoadRadius);
}

static void constable_cross_to_destination(const PharaohConstableLive *c, int32_t id)
{
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    c->set_cross_country(c->user_data, id, w->cross_country_x, w->cross_country_y,
        w->destination_x * 15, w->destination_y * 15, 0);
    c->walkers[*c->current_walker].roam_length = 0;
}

/* Native returns to the shared image tail for directions 9 and 10 by killing the walker. */
static int32_t constable_blocked(PharaohWalkerQueryRecord *w)
{
    if (w->direction == WalkerDirectionReroute || w->direction == WalkerDirectionLost) {
        w->state = WalkerStateDead;
        return 1;
    }
    return 0;
}

static void law_walker_action(const PharaohConstableLive *c, const int32_t *walk_image, const int32_t *death_image,
    const int32_t *attack_image, int32_t constable)
{
    int32_t id = *c->current_walker, home, speed, direction, frame;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    const PharaohBuildingTypeRecord *b;
    w->terrain_usage = 1;
    w->use_cross_country = 0;
    w->max_roam_length = MaxRoam;
    home = w->building_id;
    speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    b = &c->buildings[home];
    if (b->state != BuildingInUse || b->walker_id != id) w->state = WalkerStateDead;
    if (++w->animation_frame >= LawFrames) {
        w->animation_frame = 0;
        if (constable) c->look_for_criminals(c->user_data, id);
    }
    id = *c->current_walker;
    w = &c->walkers[id];
    switch (w->action_state) {
    case WalkerActionFighting:
        if (constable) c->play_sound(c->user_data, id, 10, 2);
        c->melee(c->user_data, *c->current_walker);
        break;
    case WalkerActionDying:
        c->corpse_tick(c->user_data, id);
        break;
    case LawWalkerActionCreated:
        w->is_ghost = 1;
        w->animation_frame = 0;
        if (--w->wait_ticks > 0) break;
        if (!constable_home_road(c, b)) {
            c->walkers[*c->current_walker].state = WalkerStateDead;
            break;
        }
        id = *c->current_walker;
        w = &c->walkers[id];
        w->action_state = LawWalkerActionEnterExit;
        w->destination_x = (int16_t)*c->result_x;
        w->destination_y = (int16_t)*c->result_y;
        constable_cross_to_destination(c, id);
        break;
    case LawWalkerActionEnterExit:
        w->use_cross_country = 1;
        w->is_ghost = 1;
        if (c->move_cross_country(c->user_data, id, 1) != 1) break;
        id = *c->current_walker;
        w = &c->walkers[id];
        if (c->building_grid[w->grid_offset] == home) {
            w->state = WalkerStateDead;
            break;
        }
        w->action_state = LawWalkerActionRoaming;
        c->init_roaming(c->user_data, id);
        c->walkers[*c->current_walker].roam_length = 0;
        break;
    case LawWalkerActionRoaming:
        w->is_ghost = 0;
        ++w->roam_length;
        if (w->roam_length >= w->max_roam_length) {
            if (!constable_home_road(c, b)) {
                c->walkers[*c->current_walker].state = WalkerStateDead;
            } else {
                w = &c->walkers[*c->current_walker];
                w->action_state = LawWalkerActionReturning;
                w->destination_x = (int16_t)*c->result_x;
                w->destination_y = (int16_t)*c->result_y;
                c->remove_route(c->user_data, *c->current_walker);
            }
            id = *c->current_walker;
        }
        c->roam_ticks(c->user_data, id, 1);
        break;
    case LawWalkerActionReturning:
        c->move_ticks(c->user_data, id, speed);
        id = *c->current_walker;
        w = &c->walkers[id];
        if (constable_blocked(w)) break;
        if (w->direction == WalkerDirectionArrived) {
            w->action_state = LawWalkerActionEnterExit;
            w->destination_x = b->x;
            w->destination_y = b->y;
            constable_cross_to_destination(c, id);
        }
        break;
    case LawWalkerActionChasing:
        w->terrain_usage = 0;
        if (!c->target_lost(c->user_data, id)) {
            const PharaohBuildingTypeRecord *h = &c->buildings[c->walkers[*c->current_walker].building_id];
            if (!c->road_within(c->user_data, h->x, h->y, h->size, HomeRoadRadius)) {
                c->walkers[*c->current_walker].state = WalkerStateDead;
            } else {
                w = &c->walkers[*c->current_walker];
                w->action_state = LawWalkerActionReturning;
                w->destination_x = (int16_t)*c->result_x;
                w->destination_y = (int16_t)*c->result_y;
                c->remove_route(c->user_data, *c->current_walker);
                c->walkers[*c->current_walker].roam_length = 0;
            }
        }
        id = *c->current_walker;
        c->move_ticks(c->user_data, id, speed);
        id = *c->current_walker;
        w = &c->walkers[id];
        if (constable_blocked(w)) break;
        if (w->direction == WalkerDirectionArrived) {
            const PharaohWalkerQueryRecord *t = &c->walkers[w->target_walker_id];
            w->destination_x = t->x;
            w->destination_y = t->y;
            c->remove_route(c->user_data, id);
        }
        break;
    default:
        w->action_state = LawWalkerActionCreated;
        break;
    }
    w = &c->walkers[*c->current_walker];
    if (w->action_state == WalkerActionFighting) direction = (int8_t)w->reserved_013;
    else if ((int8_t)w->direction >= 8) direction = (int8_t)w->previous_direction;
    else direction = (int8_t)w->direction;
    direction -= *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) { direction += 8; *c->image_direction = direction; }
    if (w->action_state == WalkerActionFighting) {
        if (constable) {
            c->play_sound(c->user_data, *c->current_walker, 10, 2);
            w = &c->walkers[*c->current_walker];
        }
        frame = w->combat_delay;
        if (frame < 12) w->image_id = *attack_image + *c->image_direction;
        else w->image_id = *attack_image + ((frame - 12) / 2) * 8 + *c->image_direction;
    } else if (w->action_state == WalkerActionDying) {
        w->image_id = *death_image + c->corpse_offsets[w->wait_ticks / 2];
    } else {
        w->image_id = *walk_image + w->animation_frame * 8 + direction;
    }
}

void pharaoh_walker_constable_action_live(const PharaohConstableLive *c)
{
    law_walker_action(c, c->walk_image, c->death_image, c->attack_image, 1);
}

void pharaoh_walker_magistrate_action_live(const PharaohMagistrateLive *c)
{
    law_walker_action(&c->common, c->walk_image, c->death_image, c->walk_image, 0);
}
