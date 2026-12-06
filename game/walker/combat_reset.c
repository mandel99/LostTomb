#include "pharaoh/walker/combat_reset.h"
#include "pharaoh/core/percentage_adjust.h"
#include <string.h>
_Static_assert(sizeof(PharaohWalkerTypeProperties) == 0x38, "properties stride");
_Static_assert(offsetof(PharaohWalkerTypeProperties, speed) == 0x20, "speed offset");
static void store_i32(PharaohWalkerQueryRecord *w, size_t offset, int32_t value)
{
    memcpy((uint8_t *)w + offset, &value, sizeof value);
}
/* 0x00461F90: no player counter update, unlike 0x00446650. */
void pharaoh_walker_reset_combat(const PharaohWalkerCombatResetContext *c, int32_t walker_id)
{
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    w->transport_state_124 = 0;
    w->hit_points = c->properties[w->type].maximum_damage;
    w->maximum_hit_points = c->properties[w->type].maximum_damage;
    w->transport_state_130 = 0;
    store_i32(w, 0x138, 0);
    w->combat_action_counter_134 = 0;
    w->movement_speed = c->properties[w->type].speed;
    store_i32(w, 0x140, c->properties[w->type].fast_run_tile_limit);
    store_i32(w, 0x144, c->properties[w->type].model_column_m);
    store_i32(w, 0x148, c->properties[w->type].model_column_n);
    store_i32(w, 0x150, c->properties[w->type].attack);
    w->transport_state_154 = 0;
    store_i32(w, 0x158, pharaoh_adjust_by_percentage(c->properties[w->type].attack, 20));
}
