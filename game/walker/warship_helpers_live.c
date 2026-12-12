#include "pharaoh/walker/warship_helpers_live.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,attack_timer)==0x6b && offsetof(PharaohWalkerQueryRecord,combat_delay)==0x6a &&
    offsetof(PharaohWalkerQueryRecord,route_progress)==0x3c && offsetof(PharaohWalkerQueryRecord,route_length)==0x3e &&
    offsetof(PharaohBuildingTypeRecord,runtime_value_b4)==0xb4, "warship helper fields");

enum { WharfWaitTicks = 50, SailingToWharf = 11, Corpse = 4, DockQueue = 15, FaceTicks = 20, DockedTransport = 2,
    EnemyWalkerKind = 5, VolleyTicks = 100, ProjectileType = 60,
    Arrived = 8, Blocked = 9, Lost = 10, RouteBytes = 500 };

/* After 50 idle ticks the warship claims its wharf (+0xB4) and sails to the water
   tile beside it; the shared result tile is preserved for the caller. */
void pharaoh_warship_wait_at_wharf_live(const PharaohWarshipHelpersLive *c, int32_t walker_id, int32_t *moving)
{
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    PharaohBuildingTypeRecord *wharf;
    int32_t saved_x, saved_y;
    *moving = 0;
    if (++w->wait_ticks < WharfWaitTicks) return;
    w->wait_ticks = 0;
    if (w->building_id == 0) return;
    wharf = &c->buildings[w->building_id];
    saved_x = *c->result_x;
    saved_y = *c->result_y;
    wharf->runtime_value_b4 = (int16_t)walker_id;
    w->action_state = SailingToWharf;
    c->water_tile_next_to(c->user_data, wharf->x, wharf->y, wharf->size);
    w->source_x = w->x;
    w->source_y = w->y;
    w->destination_x = (int16_t)*c->result_x;
    w->destination_y = (int16_t)*c->result_y;
    *c->result_x = saved_x;
    *c->result_y = saved_y;
    c->detach_slot(c->user_data, walker_id);
}

void pharaoh_warship_return_to_dock_live(const PharaohWarshipHelpersLive *c, int32_t walker_id, int32_t *moving)
{
    PharaohWalkerQueryRecord *w;
    c->update_boat_speed(c->user_data, walker_id, 0);
    w = &c->walkers[walker_id];
    if (w->direction == Arrived) {
        w->wait_ticks = 0;
        *moving = 0;
        if (c->order_rank(c->user_data, w->entertainment_building_id) >= 1 &&
            c->find_best_dock(c->user_data, walker_id) != w->entertainment_building_id) {
            c->assign_dock(c->user_data, walker_id);
            return;
        }
        c->enqueue(c->user_data, walker_id, w->entertainment_building_id);
        w->action_state = DockQueue;
    } else if (w->direction == Blocked) {
        c->detach_slot(c->user_data, walker_id);
    } else if (w->direction == Lost) {
        w->action_state = Corpse;
    }
}

/* The attack timer (+0x6B) waits for the type's fire delay, then looks for an enemy in
   range; +0x6A runs a 100-tick volley whose first tick launches the projectile. */
void pharaoh_warship_fire_at_enemy_live(const PharaohWarshipHelpersLive *c, int32_t walker_id)
{
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    uint8_t timer = ++w->attack_timer;
    if (timer > pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->missile_delay) {
        w->attack_timer = 0;
        w->combat_delay = c->find_enemy(c->user_data, walker_id, pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->missile_range) ? 1 : 0;
    }
    if (w->combat_delay == 0) return;
    if (w->combat_delay == 1)
        c->fire_projectile(c->user_data, walker_id, w->x, w->y, *c->result_x, *c->result_y, ProjectileType);
    if (++w->combat_delay > VolleyTicks) w->combat_delay = 0;
}

void pharaoh_warship_face_enemy_live(const PharaohWarshipHelpersLive *c, int32_t walker_id)
{
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    const PharaohWalkerQueryRecord *enemy;
    if (++w->wait_ticks < FaceTicks) return;
    w->wait_ticks = 0;
    if (w->transport_state_154 == DockedTransport) return;
    enemy = &c->walkers[c->nearest_enemy(c->user_data, walker_id, EnemyWalkerKind)];
    w->previous_direction = c->target_direction(c->user_data, w->x, w->y, enemy->x, enemy->y);
}

/* Next direction of a routed walker, 8 at the end of its route; without a route the
   general direction decides between arrived (8) and lost (10). */
uint32_t pharaoh_walker_peek_route_direction_live(const PharaohWarshipHelpersLive *c, int32_t walker_id)
{
    const PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    if (w->slot_link_id > 0) {
        if (w->route_progress >= w->route_length) return Arrived;
        return c->route_bytes[w->slot_link_id * RouteBytes + w->route_progress];
    }
    if (c->general_direction(c->user_data, w->x, w->y, w->destination_x, w->destination_y) == Arrived) return Arrived;
    return Lost;
}
