#include "pharaoh/walker/fireman_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include <string.h>

enum { WalkerDead = 2, BuildingInUse = 1, BurningRuin = 99, MaxRoam = 640,
    WalkGroup = 45, CorpseGroup = 46, DouseGroup = 47, /* 0x00F55D1C, 0x00F55D24, 0x00F55D2C */
    DouseSound = 0x9D, DouseFrames = 36 };

static PharaohWalkerQueryRecord *current(const PharaohFiremanLive *c)
{
    return &c->walkers[*c->current_walker];
}

/* Start the trip across country to (x, y). */
static void leave_for(const PharaohFiremanLive *c, PharaohWalkerQueryRecord *w, int16_t x, int16_t y)
{
    w->action_state = FiremanActionLeaving;
    w->destination_x = x;
    w->destination_y = y;
    c->cross_country_setup(c->user_data, *c->current_walker, w->cross_country_x, w->cross_country_y,
        w->destination_x * 15, w->destination_y * 15, 0);
    current(c)->roam_length = 0;
}

/* Walk back along the road from the tile found by the road search. */
static int return_home(const PharaohFiremanLive *c, const PharaohBuildingTypeRecord *home)
{
    PharaohWalkerQueryRecord *w;
    if (!c->road_within(c->user_data, home->x, home->y, home->size, 2)) {
        current(c)->state = WalkerDead;
        return 0;
    }
    w = current(c);
    w->action_state = FiremanActionReturning;
    w->destination_x = (int16_t)*c->result_x;
    w->destination_y = (int16_t)*c->result_y;
    c->detach_slot(c->user_data, *c->current_walker);
    return 1;
}

static void douse(const PharaohFiremanLive *c, PharaohWalkerQueryRecord *w)
{
    PharaohBuildingTypeRecord *fire = &c->buildings[w->entertainment_building_id];
    int32_t dx, dy, direction;

    dx = w->x > fire->x ? w->x - fire->x : w->x < fire->x ? fire->x - w->x : 0;
    *c->distance_x = dx;
    dy = w->y > fire->y ? w->y - fire->y : w->y < fire->y ? fire->y - w->y : 0;
    *c->distance_y = dy;
    if (dx < dy) dx = dy;
    if (fire->state != BuildingInUse || fire->building_type != BurningRuin || dx >= 2) {
        w->wait_ticks = 1;
    } else {
        fire->ruin_timer = 32;
        c->play_sound(c->user_data, DouseSound);
    }
    w = current(c);
    direction = c->direction_to(c->user_data, w->x, w->y, fire->x, fire->y);
    w->reserved_013 = (uint8_t)direction;
    if ((int8_t)direction >= 8) w->reserved_013 = 0;
    if (--w->wait_ticks > 0 || (int16_t)w->destination_payload_074 < DouseFrames) return;
    w->reserved_06b = 20;
    if (c->dispatch_to_fire(c->user_data, *c->current_walker)) return;
    (void)return_home(c, &c->buildings[current(c)->building_id]);
}

void pharaoh_walker_fireman_action_live(const PharaohFiremanLive *c)
{
    PharaohWalkerQueryRecord *w = current(c);
    const int32_t home_id = w->building_id;
    const int32_t speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    const PharaohBuildingTypeRecord *home = &c->buildings[home_id];
    int32_t direction, group;

    w->terrain_usage = 1;
    w->use_cross_country = 0;
    w->max_roam_length = MaxRoam;
    if (home->state != BuildingInUse || home->walker_id != *c->current_walker) w->state = WalkerDead;
    if (++w->animation_frame >= 12) w->animation_frame = 0;
    c->dispatch_to_fire(c->user_data, *c->current_walker);
    w = current(c);
    switch (w->action_state) {
    case WalkerActionFighting: c->melee(c->user_data, *c->current_walker); break;
    case WalkerActionDying: c->corpse_tick(c->user_data, *c->current_walker); break;
    case FiremanActionAtHome:
        w->is_ghost = 1;
        w->animation_frame = 0;
        if (--w->wait_ticks > 0) break;
        if (!c->road_within(c->user_data, home->x, home->y, home->size, 2)) {
            current(c)->state = WalkerDead;
            break;
        }
        leave_for(c, current(c), home->road_access_x, home->road_access_y);
        break;
    case FiremanActionLeaving:
        w->use_cross_country = 1;
        w->is_ghost = 1;
        if (c->move_cross_country(c->user_data, *c->current_walker, 1) != 1) break;
        w = current(c);
        if (c->building_ids[w->grid_offset] == home_id) {
            w->state = WalkerDead;
            break;
        }
        w->action_state = FiremanActionRoaming;
        c->patrol(c->user_data, *c->current_walker);
        current(c)->roam_length = 0;
        break;
    case FiremanActionRoaming:
        w->is_ghost = 0;
        if (++w->roam_length >= w->max_roam_length) {
            if (!c->road_within(c->user_data, home->x, home->y, home->size, 2)) {
                current(c)->state = WalkerDead;
                c->roam_update(c->user_data, *c->current_walker, 1);
                break;
            }
            w = current(c);
            w->action_state = FiremanActionReturning;
            w->destination_x = (int16_t)*c->result_x;
            w->destination_y = (int16_t)*c->result_y;
            c->detach_slot(c->user_data, *c->current_walker);
        }
        c->roam_update(c->user_data, *c->current_walker, 1);
        break;
    case FiremanActionReturning:
        c->move(c->user_data, *c->current_walker, speed);
        w = current(c);
        if (w->direction == WalkerDirectionReroute || w->direction == WalkerDirectionLost) w->state = WalkerDead;
        else if (w->direction == WalkerDirectionArrived) leave_for(c, w, home->x, home->y);
        break;
    case FiremanActionGoingToFire:
        w->terrain_usage = 0;
        c->move(c->user_data, *c->current_walker, speed);
        w = current(c);
        if (w->direction == WalkerDirectionReroute || w->direction == WalkerDirectionLost) {
            w->state = WalkerDead;
        } else if (w->direction == WalkerDirectionArrived) {
            w->action_state = FiremanActionDousing;
            c->detach_slot(c->user_data, *c->current_walker);
            w = current(c);
            w->roam_length = 0;
            w->wait_ticks = 50;
            w->destination_payload_074 = 0;
        }
        break;
    case FiremanActionDousing: douse(c, w); break;
    default: w->action_state = FiremanActionAtHome; break;
    }
    w = current(c);
    if (w->action_state == FiremanActionDousing || w->action_state == WalkerActionFighting) direction = (int8_t)w->reserved_013;
    else direction = (int8_t)w->direction < 8 ? (int8_t)w->direction : (int8_t)w->previous_direction;
    direction -= *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) {
        direction += 8;
        *c->image_direction = direction;
    }
    if (w->action_state == FiremanActionDousing) {
        const int16_t frame = (int16_t)(w->destination_payload_074 + 1);
        w->destination_payload_074 = (uint16_t)frame;
        w->image_id = c->image_groups[DouseGroup][0] + (frame >= DouseFrames ? 0 : frame * 8) + direction;
    } else if (w->action_state == WalkerActionFighting) {
        w->image_id = c->image_groups[WalkGroup][0] + direction;
    } else if (w->action_state == WalkerActionDying) {
        w->image_id = c->corpse_offsets[w->wait_ticks / 2] + c->image_groups[CorpseGroup][0];
    } else {
        group = WalkGroup;
        w->image_id = c->image_groups[group][0] + w->animation_frame * 8 + direction;
    }
}
