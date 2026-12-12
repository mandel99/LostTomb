/* Combat fields of a newly created fighting walker. */
#include "pharaoh/walker/combat_init.h"

#include <stddef.h>
#include <string.h>

#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/scenario/player_record.h"

_Static_assert(sizeof(PharaohWalkerTypeProperties) == 0x38, "native walker property stride");

_Static_assert(offsetof(PharaohWalkerQueryRecord, transport_state_124) == 0x124 &&
    offsetof(PharaohWalkerQueryRecord, combat_action_counter_134) == 0x134 &&
    offsetof(PharaohWalkerQueryRecord, hunter_building_id) == 0x138 &&
    offsetof(PharaohWalkerQueryRecord, fast_run_tile_limit) == 0x140 &&
    offsetof(PharaohWalkerQueryRecord, combat_property_144) == 0x144 &&
    offsetof(PharaohWalkerQueryRecord, frame_tick) == 0x148 &&
    offsetof(PharaohWalkerQueryRecord, combat_attack) == 0x150 &&
    offsetof(PharaohWalkerQueryRecord, transport_state_154) == 0x154 &&
    offsetof(PharaohWalkerQueryRecord, combat_attack_bonus) == 0x158 &&
    offsetof(PharaohScenarioPlayerRuntime, boats_out) == 0x49a0,
    "combat init fields keep the native offsets");

void pharaoh_walker_init_combat(PharaohWalkerCombatInitContext *c, int32_t walker_id)
{
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    PharaohScenarioPlayerRuntime *player =
        (PharaohScenarioPlayerRuntime *)(void *)c->players + *c->current_player;

    w->transport_state_124 = 0;
    w->hit_points = c->properties[w->type].maximum_damage;
    w->maximum_hit_points = c->properties[w->type].maximum_damage;
    w->transport_state_130 = 0;
    w->hunter_building_id = 0;
    w->combat_action_counter_134 = 0;
    w->movement_speed = c->properties[w->type].speed;
    w->fast_run_tile_limit = c->properties[w->type].fast_run_tile_limit;
    w->combat_property_144 = c->properties[w->type].model_column_m;
    w->frame_tick = c->properties[w->type].model_column_n;
    w->combat_attack = c->properties[w->type].attack;
    w->transport_state_154 = 0;
    w->combat_attack_bonus = pharaoh_adjust_by_percentage(c->properties[w->type].attack, 20);
    player->boats_out = (int32_t)((uint32_t)player->boats_out + 1u);
}
