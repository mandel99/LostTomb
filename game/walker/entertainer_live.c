#include "pharaoh/walker/entertainer_live.h"
#include "pharaoh/walker/walker_action_ids.h"

enum { WalkerDead = 2, CartGroup = 116 /* 0x00F55F54 */ };

static PharaohWalkerQueryRecord *current(const PharaohEntertainerLive *c)
{
    return &c->walkers[*c->current_walker];
}

/* Native jump table 0x004913A4: walk and death image groups by walker type. */
static void image_groups(uint8_t type, int32_t *walk, int32_t *death)
{
    switch (type) {
    case 15: *walk = 0xa9; *death = 0xaa; break;
    case 16: *walk = 0xe6; *death = 0xe7; break;
    case 17: *walk = 0xa7; *death = 0xa8; break;
    case 105: *walk = 0x2a7; *death = 0x2a8; break;
    default: *walk = 0xab; *death = 0xac; break;
    }
}

static void set_dead(const PharaohEntertainerLive *c)
{
    current(c)->state = WalkerDead;
}

/* Cross country to the road tile the last road search found. */
static void leave_home(const PharaohEntertainerLive *c)
{
    PharaohWalkerQueryRecord *w = current(c);
    const int16_t y = (int16_t)*c->result_y;
    w->action_state = EntertainerActionCrossing;
    w->destination_x = (int16_t)*c->result_x;
    w->destination_y = y;
    c->cross_country_setup(c->user_data, *c->current_walker, w->cross_country_x,
        w->cross_country_y, w->destination_x * 15, y * 15, 0);
    current(c)->roam_length = 0;
}

static void go_to_venue(const PharaohEntertainerLive *c)
{
    PharaohWalkerQueryRecord *w;
    const int32_t venue = c->find_venue(c->user_data, *c->current_walker);
    if (venue == 0) {
        set_dead(c);
        return;
    }
    if (c->road_within(c->user_data, c->buildings[venue].x, c->buildings[venue].y,
            c->buildings[venue].size, 2) == 0) {
        set_dead(c);
        return;
    }
    w = current(c);
    w->entertainment_building_id = (int16_t)venue;
    w->action_state = EntertainerActionGoingToVenue;
    w->destination_x = (int16_t)*c->result_x;
    w->destination_y = (int16_t)*c->result_y;
    w->roam_length = 0;
}

void pharaoh_walker_entertainer_action_live(const PharaohEntertainerLive *c)
{
    PharaohWalkerQueryRecord *w = current(c);
    const int32_t speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    const PharaohBuildingTypeRecord *home = &c->buildings[w->building_id];
    int32_t direction, walk, death;

    w->cart_image_id = c->image_groups[CartGroup][0];
    w->terrain_usage = 1;
    w->use_cross_country = 0;
    w->max_roam_length = 0x200;
    if (++w->animation_frame >= 12) w->animation_frame = 0;

    switch (w->action_state) {
    case WalkerActionFighting:
        c->melee(c->user_data, *c->current_walker);
        w = current(c);
        if (++w->animation_frame >= 32) w->animation_frame = 0;
        break;
    case WalkerActionDying:
        c->corpse_tick(c->user_data, *c->current_walker);
        break;
    case EntertainerActionAtHome:
        w->is_ghost = 1;
        w->animation_frame = 0;
        w->reserved_06b = 0;
        if (--w->wait_ticks > 0) break;
        if (c->road_within(c->user_data, home->road_access_x, home->road_access_y, home->size,
                2) == 0)
            set_dead(c);
        else
            leave_home(c);
        break;
    case EntertainerActionCrossing:
        w->use_cross_country = 1;
        w->is_ghost = 1;
        if (c->cross_country_advance(c->user_data, *c->current_walker, 1) == 1) go_to_venue(c);
        current(c)->is_ghost = 1;
        break;
    case EntertainerActionGoingToVenue:
        w->is_ghost = 0;
        if (++w->roam_length >= 0xc80) w->state = WalkerDead;
        c->move_ticks(c->user_data, *c->current_walker, speed);
        w = current(c);
        if (w->direction == WalkerDirectionArrived) {
            c->update_show_days(c->user_data, *c->current_walker);
            set_dead(c);
        } else if (w->direction == WalkerDirectionReroute) {
            c->remove_route(c->user_data, *c->current_walker);
        } else if (w->direction == WalkerDirectionLost) {
            w->state = WalkerDead;
        }
        break;
    case EntertainerActionRoaming:
        w->is_ghost = 0;
        if (++w->roam_length >= w->max_roam_length) {
            if (c->road_within(c->user_data, home->x, home->y, home->size, 2) == 0) {
                set_dead(c);
            } else {
                w = current(c);
                w->action_state = EntertainerActionReturning;
                w->destination_x = (int16_t)*c->result_x;
                w->destination_y = (int16_t)*c->result_y;
            }
        }
        c->roam_ticks(c->user_data, *c->current_walker, 1);
        break;
    case EntertainerActionReturning:
        c->move_ticks(c->user_data, *c->current_walker, speed);
        w = current(c);
        if (w->direction == WalkerDirectionReroute || w->direction == WalkerDirectionLost || w->direction == WalkerDirectionArrived) w->state = WalkerDead;
        break;
    case EntertainerActionWaitingForFerry:
        w->is_ghost = 1;
        if (++w->wait_ticks > 100) {
            w->wait_ticks = 0;
            if (!c->queued_for_ferry(c->user_data, *c->current_walker))
                current(c)->action_state = EntertainerActionAtHome;
        }
        break;
    case EntertainerActionStanding:
        w->animation_frame = 0;
        break;
    default:
        w->action_state = EntertainerActionAtHome;
        break;
    }

    w = current(c);
    direction = (int8_t)w->direction < 8 ? (int8_t)w->direction : (int8_t)w->previous_direction;
    direction -= *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) {
        direction += 8;
        *c->image_direction = direction;
    }
    image_groups(w->type, &walk, &death);
    if (w->action_state == WalkerActionDying)
        w->image_id = c->image_groups[death][0] + (w->wait_ticks >= 8 ? 7 : w->wait_ticks);
    else
        w->image_id = c->image_groups[walk][0] + w->animation_frame * 8 + direction;
}
