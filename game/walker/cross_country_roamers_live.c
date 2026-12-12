#include "pharaoh/walker/cross_country_roamers_live.h"
#include "pharaoh/walker/walker_action_ids.h"

enum { BuildingInUse = 1, WalkerDead = 2 };

typedef struct RoamerKind {
    int16_t max_roam;
    int32_t walk_group;
    int return_to_road_access; /* the architect heads for the stored road tile */
    int reset_wait;            /* the architect also clears the wait on an unknown action */
} RoamerKind;

static PharaohWalkerQueryRecord *current(const PharaohCrossCountryRoamerLive *c)
{
    return &c->walkers[*c->current_walker];
}

/* Cross country to (x, y) from the walker's own cross-country position. */
static void head_for(const PharaohCrossCountryRoamerLive *c, int16_t x, int16_t y)
{
    PharaohWalkerQueryRecord *w = current(c);
    w->action_state = CrossCountryRoamerActionCrossing;
    w->destination_x = x;
    w->destination_y = y;
    c->cross_country_setup(c->user_data, *c->current_walker, w->cross_country_x,
        w->cross_country_y, w->destination_x * 15, y * 15, 0);
    current(c)->roam_length = 0;
}

static void cross_country_roamer(const PharaohCrossCountryRoamerLive *c, const RoamerKind *k)
{
    PharaohWalkerQueryRecord *w = current(c);
    const int32_t speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    const int32_t home_id = w->building_id;
    const PharaohBuildingTypeRecord *home = &c->buildings[home_id];
    int32_t direction;

    w->terrain_usage = 1;
    w->use_cross_country = 0;
    w->max_roam_length = k->max_roam;
    if (home->state != BuildingInUse || home->walker_id != *c->current_walker) w->state = WalkerDead;
    if (++w->animation_frame >= 12) w->animation_frame = 0;

    switch (w->action_state) {
    case WalkerActionFighting:
        c->melee(c->user_data, *c->current_walker);
        break;
    case WalkerActionDying:
        c->corpse_tick(c->user_data, *c->current_walker);
        break;
    case CrossCountryRoamerActionAtHome:
        w->is_ghost = 1;
        w->animation_frame = 0;
        if (--w->wait_ticks > 0) break;
        if (c->road_within(c->user_data, home->x, home->y, home->size, 2) == 0) {
            current(c)->state = WalkerDead;
        } else if (k->return_to_road_access) {
            head_for(c, home->road_access_x, home->road_access_y);
        } else {
            head_for(c, (int16_t)*c->result_x, (int16_t)*c->result_y);
        }
        break;
    case CrossCountryRoamerActionCrossing:
        w->use_cross_country = 1;
        w->is_ghost = 1;
        if (c->cross_country_advance(c->user_data, *c->current_walker, 1) != 1) break;
        w = current(c);
        if (c->building_grid[w->grid_offset] == home_id) {
            w->state = WalkerDead;
        } else {
            w->action_state = CrossCountryRoamerActionRoaming;
            c->patrol_target(c->user_data, *c->current_walker);
            current(c)->roam_length = 0;
        }
        break;
    case CrossCountryRoamerActionRoaming:
        w->is_ghost = 0;
        if (++w->roam_length >= w->max_roam_length) {
            if (c->road_within(c->user_data, home->x, home->y, home->size, 2) == 0) {
                current(c)->state = WalkerDead;
            } else {
                w = current(c);
                w->action_state = CrossCountryRoamerActionReturning;
                w->destination_x = (int16_t)*c->result_x;
                w->destination_y = (int16_t)*c->result_y;
            }
        }
        c->roam_ticks(c->user_data, *c->current_walker, 1);
        break;
    case CrossCountryRoamerActionReturning:
        c->move_ticks(c->user_data, *c->current_walker, speed);
        w = current(c);
        if (w->direction == WalkerDirectionReroute || w->direction == WalkerDirectionLost) w->state = WalkerDead;
        else if (w->direction == WalkerDirectionArrived) head_for(c, home->x, home->y);
        break;
    default:
        w->action_state = CrossCountryRoamerActionAtHome;
        if (k->reset_wait) w->wait_ticks = 0;
        break;
    }

    w = current(c);
    direction = (int8_t)w->direction - *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) {
        direction += 8;
        *c->image_direction = direction;
    }
    if (w->action_state == WalkerActionDying)
        w->image_id = c->corpse_offsets[w->wait_ticks / 2] + c->image_groups[k->walk_group + 1][0];
    else
        w->image_id = c->image_groups[k->walk_group][0] + w->animation_frame * 8 + direction;
}

void pharaoh_walker_tax_collector_action_live(const PharaohCrossCountryRoamerLive *c)
{
    static const RoamerKind tax_collector = {0x200, 80, 0, 0}; /* 0x00F55E34 */
    cross_country_roamer(c, &tax_collector);
}

void pharaoh_walker_architect_action_live(const PharaohCrossCountryRoamerLive *c)
{
    static const RoamerKind architect = {0x280, 43, 1, 1}; /* 0x00F55D0C */
    cross_country_roamer(c, &architect);
}
