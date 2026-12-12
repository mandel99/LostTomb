/* Army tick: invading formations and herds (0x004B7790, 0x004B8CF0,
 * 0x004B92E0). */
#include "pharaoh/military/army_update.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/military/formation_ids.h"

#include <stdbool.h>

enum {
    ROW = 0xe4,
    LAST_FORMATION = PHARAOH_ARMY_FORMATION_COUNT - 1,
    STATE_IN_USE = 1,
    WALKER_ALIVE = 1,
    WALKER_ARCHER = 11, WALKER_CHARIOTEER = 13,
    ACTION_FLEEING = 3, ACTION_CORPSE = 4, ACTION_ATTACK = 5,
    ACTION_HERD_MOVE = 8, ACTION_HERD_SPAWNED = 0x18,
    HERD_ACTION_HUNTED = 0x11
};

static PharaohScenarioEvent *invasion_next(const PharaohArmyUpdateContext *c,
    const PharaohScenarioEvent *previous)
{
    return pharaoh_scenario_invasion_next(c->events, *c->event_count, previous,
        true, c->invasion_search_flag, c->current_event_index);
}

static PharaohScenarioInvasionData *invasion_army(const PharaohArmyUpdateContext *c,
    int32_t invasion_id)
{
    return &pharaoh_scenario_invasion_event_at(c->events,
        (size_t)*c->event_count, invasion_id)->data.invasion_data;
}

static void flee(const PharaohArmyUpdateContext *c, const PharaohArmyFormation *f)
{
    for (int32_t n = 0; n < 16; ++n) {
        const int32_t walker_id = f->member_ids[n];
        PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
        if (w->action_state != ACTION_ATTACK && w->action_state != ACTION_CORPSE &&
            w->action_state != ACTION_FLEEING) {
            w->action_state = ACTION_FLEEING;
            pharaoh_walker_detach_slot_link(c->walkers, c->slot_walkers, walker_id);
        }
    }
}

/* Choose the army destination once per army and tick (first formation). */
static void plan_army(const PharaohArmyUpdateContext *c, PharaohArmyFormation *f,
    int32_t id, PharaohScenarioInvasionData *army, int32_t *roman_distance)
{
    const PharaohArmyOperations *op = c->operations;

    army->first_formation_id = (int16_t)id;
    army->home_x = f->x;
    army->home_y = f->y;
    army->layout = f->layout;
    *roman_distance = 0;
    pharaoh_map_routing_weighted_distances(c->routing, f->x, f->y, -2, -2, 0, 100000);
    if (op->maximum_soldier_strength(c->user_data, f->x, f->y, 16) != 0)
        *roman_distance = 1;
    else if (op->maximum_soldier_strength(c->user_data, f->x, f->y, 32) != 0)
        *roman_distance = 2;
    if (army->ignore_soldiers != 0) {
        *roman_distance = 0;
    } else if (*roman_distance == 1) {
        army->destination_x = (int16_t)*c->map_result_x;
        army->destination_y = (int16_t)*c->map_result_y;
        army->destination_building_id = 0;
        return;
    }
    if (op->set_enemy_target_building(c->user_data, id) != 0) {
        f->ticks_without_target = 0;
    } else if (++f->ticks_without_target > 0x30) {
        f->months_low_morale = 1;
    }
    army->destination_x = f->destination_x;
    army->destination_y = f->destination_y;
    army->destination_building_id = f->destination_building_id;
}

static void update_enemy(const PharaohArmyUpdateContext *c, PharaohArmyFormation *f,
    int32_t id, int32_t *roman_distance)
{
    const PharaohArmyOperations *op = c->operations;
    PharaohScenarioInvasionData *army = invasion_army(c, f->invasion_id);
    bool halt = false, regroup = false, attack = false;
    int32_t target = 0;

    if (c->formation_totals[0] * 2 < c->formation_totals[2] && f->walker_type != WALKER_ARCHER)
        army->ignore_soldiers = 1;
    if (f->missile_fired != 0) --f->missile_fired;
    if (f->missile_attack_timeout != 0) --f->missile_attack_timeout;
    if (f->recent_fight != 0) --f->recent_fight;
    if (c->players[*c->current_player].soldiers <= 0) {
        f->recent_fight = 0;
        f->missile_attack_timeout = 0;
        f->missile_fired = 0;
    }
    for (int32_t n = 0; n < 16; ++n) {
        const PharaohWalkerQueryRecord *w = &c->walkers[f->member_ids[n]];
        if (w->action_state == ACTION_ATTACK) {
            const PharaohWalkerQueryRecord *o = &c->walkers[w->combat_value_090];
            if (o->state == WALKER_ALIVE && o->action_state != ACTION_CORPSE &&
                o->type >= WALKER_ARCHER && o->type <= WALKER_CHARIOTEER)
                f->recent_fight = 6;
        }
    }
    if (f->months_very_low_morale != 0 || f->months_low_morale != 0) {
        flee(c, f);
        return;
    }
    if (f->member_ids[0] != 0 && c->walkers[f->member_ids[0]].state == WALKER_ALIVE) {
        f->x = c->walkers[f->member_ids[0]].x;
        f->y = c->walkers[f->member_ids[0]].y;
    }
    army = invasion_army(c, f->invasion_id);
    if (army->first_formation_id == 0) plan_army(c, f, id, army, roman_distance);
    f->enemy_legion_index = army->formation_count++;
    ++f->wait_ticks;
    f->destination_x = army->destination_x;
    f->destination_y = army->destination_y;
    f->destination_building_id = army->destination_building_id;

    if (f->missile_fired != 0) {
        halt = true;
    } else if (f->missile_attack_timeout != 0) {
        target = f->missile_attack_formation_id;
        attack = true;
    } else if (f->wait_ticks < 0x20) {
        regroup = true;
        f->duration_advance = 4;
    } else if (army->ignore_soldiers == 0) {
        int16_t next_regroup, next_advance, next_halt;
        if (army->layout == FormationLayoutMob || army->layout == 12) {
            next_regroup = 2;
            if (f->enemy_legion_index <= 1 && f->enemy_legion_index >= 0) {
                next_advance = 4; next_halt = 2;
            } else if (f->enemy_legion_index == 2 || f->enemy_legion_index == 3) {
                next_advance = 5; next_halt = 3;
            } else {
                next_advance = 6; next_halt = 4;
            }
            if (*roman_distance == 0) {
                next_advance += 6; --next_halt; next_regroup = 1;
            }
        } else if (*roman_distance == 0) {
            next_regroup = 1; next_advance = 12; next_halt = 1;
        } else {
            next_regroup = 6; next_advance = 4; next_halt = 2;
        }
        if (f->duration_halt != 0) {
            halt = true;
            f->duration_advance = 0;
            f->duration_regroup = 0;
            if (--f->duration_halt <= 0) {
                f->duration_regroup = next_regroup;
                op->reset_enemy_walkers(c->user_data, id);
            }
        } else if (f->duration_regroup != 0) {
            f->duration_advance = 0;
            f->duration_halt = 0;
            regroup = true;
            if (--f->duration_regroup <= 0) {
                f->duration_advance = next_advance;
                op->reset_enemy_walkers(c->user_data, id);
                regroup = false;
            }
        } else {
            f->duration_regroup = 0;
            f->duration_halt = 0;
            if (--f->duration_advance <= 0) {
                f->duration_halt = next_halt;
                op->reset_enemy_walkers(c->user_data, id);
                halt = true;
            }
        }
    }
    if (f->wait_ticks > 0x2d) op->set_enemies_fleeing(c->user_data);
    if (halt) {
        f->destination_x = f->x;
        f->destination_y = f->y;
    } else if (attack) {
        if (target < 1) {
            f->destination_x = army->destination_x;
            f->destination_y = army->destination_y;
        } else if (c->formations[target].member_count != 0) {
            f->destination_x = c->formations[target].x;
            f->destination_y = c->formations[target].y;
        }
    } else if (regroup) {
        const int32_t index = f->enemy_legion_index +
            ((int32_t)(f->orientation >> 1) + army->layout * 4) * 20;
        if (op->enemy_move_to(c->user_data, id,
                c->regroup_offsets[index][0] + army->home_x,
                c->regroup_offsets[index][1] + army->home_y) != 0) {
            f->destination_x = (int16_t)*c->move_result_x;
            f->destination_y = (int16_t)*c->move_result_y;
        }
    }
}

void pharaoh_formation_enemy_update(const PharaohArmyUpdateContext *c)
{
    const PharaohArmyOperations *op = c->operations;
    PharaohScenarioEvent *event;
    int32_t roman_distance = 0;

    if (c->formation_totals[3] < 1) {
        for (event = invasion_next(c, NULL); event; event = invasion_next(c, event))
            event->data.invasion_data.ignore_soldiers = 0;
        op->set_enemy_destination(c->user_data, 0);
        return;
    }
    if (++*c->soldier_strength_ticks > 4) {
        *c->soldier_strength_ticks = 0;
        op->update_soldier_strength(c->user_data);
    }
    for (event = invasion_next(c, NULL); event; event = invasion_next(c, event)) {
        event->data.invasion_data.first_formation_id = 0;
        event->data.invasion_data.formation_count = 0;
    }
    for (int32_t id = 1; id <= LAST_FORMATION; ++id) {
        PharaohArmyFormation *f = &c->formations[id];
        if (f->state == STATE_IN_USE && f->is_legion == 0 && f->herd_kind == 0)
            update_enemy(c, f, id, &roman_distance);
    }
    op->set_enemy_destination(c->user_data, 0);
}

static uint32_t seed_1(const PharaohArmyUpdateContext *c)
{
    return c->random->values->seed_1;
}

/* Sixteen-tile search from a random start; true with the matching index. */
/* Returns 1 for a free spawn tile, 0 when all 16 tiles were tried and the
 * last one passes the re-check, -1 when the native leaves the update. The
 * native re-queries the terrain kind of the chosen (or last) tile. */
static int32_t find_spawn_tile(const PharaohArmyUpdateContext *c,
    const PharaohArmyFormation *f, int8_t mode, uint32_t *index)
{
    uint32_t i = seed_1(c) & 0xfu;
    int32_t n, tile = 0;
    for (n = 0; n < 16; ++n) {
        tile = f->home_x + *c->grid_origin + c->spawn_offsets[i][0] +
            (c->spawn_offsets[i][1] + f->home_y) * ROW;
        if ((uint8_t)pharaoh_editor_terrain_kind_result(c->terrain_kind,
                c->terrain[tile], mode) != 0 && c->building_grid[tile] == 0)
            break;
        if (++i > 0xf) i = 0;
    }
    if (n == 16 && c->building_grid[tile] != 0) return -1;
    if ((uint8_t)pharaoh_editor_terrain_kind_result(c->terrain_kind,
            c->terrain[tile], mode) == 0) return -1;
    if (n == 16) return 0;
    *index = i;
    return 1;
}

static void spawn_animal(const PharaohArmyUpdateContext *c, const PharaohArmyFormation *f,
    int32_t id, int32_t x, int32_t y, int8_t direction)
{
    const int32_t walker_id = pharaoh_walker_create(c->walker_create,
        (uint8_t)f->walker_type, f->walker_type, x, y, direction);
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    w->action_state = ACTION_HERD_SPAWNED;
    w->herd_target_id_60 = (int16_t)id;
    w->wait_ticks = 10;
}

/* Roam target: a random reachable tile near the destination, or home. */
static bool roam_target(const PharaohArmyUpdateContext *c, const PharaohArmyFormation *f,
    int32_t radius, int8_t mode, int32_t *x, int32_t *y)
{
    if (f->destination_x != f->home_x || f->destination_y != f->home_y) {
        pharaoh_random_generator_advance(c->random);
        if ((seed_1(c) & 7u) == 0) {
            *x = f->home_x;
            *y = f->home_y;
            return true;
        }
    }
    return pharaoh_map_find_reachable_animal_tile(c->routing, f->destination_x,
        f->destination_y, radius, x, y, mode) != 0;
}

static bool move_herd(const PharaohArmyUpdateContext *c, PharaohArmyFormation *f,
    int32_t id, int32_t x, int32_t y)
{
    if (c->operations->enemy_move_to(c->user_data, id, x, y) == 0) return false;
    f->destination_x = (int16_t)*c->move_result_x;
    f->destination_y = (int16_t)*c->move_result_y;
    return true;
}

/* herd_kind 1: rules by scenario variant and difficulty. */
static void update_variant_herd(const PharaohArmyUpdateContext *c, PharaohArmyFormation *f,
    int32_t id, const PharaohArmyHerdRule *rule)
{
    f->walker_type = (int16_t)rule->walker_type;
    f->maximum_walkers = (uint8_t)rule->maximum_walkers;
    if (f->member_count < f->maximum_walkers &&
        (rule->no_respawn == 0 || f->member_count != 0)) {
        uint32_t i;
        if (rule->spawn_delay >= (int32_t)++f->herd_spawn_ticks) return;
        f->herd_spawn_ticks = 0;
        pharaoh_random_generator_advance(c->random);
        if (find_spawn_tile(c, f, 0, &i) != 1) return;
        pharaoh_random_generator_advance(c->random);
        spawn_animal(c, f, id, c->spawn_offsets_alt[i][0] + f->home_x,
            c->spawn_offsets_alt[i][1] + f->home_y, (int8_t)(seed_1(c) & 7u));
        return;
    }
    f->herd_move_ticks = (int16_t)(f->herd_move_ticks + 1);
    if (rule->move_delay < f->herd_move_ticks) {
        int32_t radius = rule->move_radius;
        int32_t x = f->destination_x, y = f->destination_y;
        f->herd_move_ticks = 0;
        f->herd_move_flag = 0;
        radius >>= 1;
        if (radius != 0)
            radius += (int32_t)pharaoh_crt_random_next(c->crt_random) % radius;
        if (!roam_target(c, f, radius, 0, &x, &y)) return;
        move_herd(c, f, id, x, y);
    }
}

static void update_herd(const PharaohArmyUpdateContext *c, PharaohArmyFormation *f,
    int32_t id, const PharaohArmyHerdRule *rule, bool fast_spawn)
{
    int32_t radius, x, y;

    f->walker_type = (int16_t)rule->walker_type;
    f->maximum_walkers = (uint8_t)rule->maximum_walkers;
    /* The native discards these two counts (0x004EAA60 / 0x004EAA10). */
    (void)pharaoh_herd_animals_count_action_for_building(c->walkers, id, 0x10);
    (void)pharaoh_herd_animals_count_active_for_building(c->walkers, id);
    f->herd_action = pharaoh_herd_animals_count_action_for_building(c->walkers, id,
        HERD_ACTION_HUNTED) != 0 ? HERD_ACTION_HUNTED : 0;
    if (f->member_count < f->maximum_walkers) {
        const int32_t delay = fast_spawn ? rule->spawn_delay / 2 : rule->spawn_delay;
        if (delay < (int32_t)++f->herd_spawn_ticks) {
            uint32_t i;
            f->herd_spawn_ticks = 0;
            pharaoh_random_generator_advance(c->random);
            const int32_t found = find_spawn_tile(c, f, 1, &i);
            if (found < 0) return;
            if (found > 0)
                spawn_animal(c, f, id, c->spawn_offsets[i][0] + f->home_x,
                    c->spawn_offsets[i][1] + f->home_y, 0);
        }
    }
    f->herd_move_ticks = (int16_t)(f->herd_move_ticks + 1);
    if (f->herd_move_ticks <= rule->move_delay ||
        pharaoh_herd_animals_count_action_for_building(c->walkers, id, 0xe) != 0 ||
        pharaoh_herd_animals_count_action_for_building(c->walkers, id, 0x10) != 0 ||
        f->herd_action == HERD_ACTION_HUNTED) return;
    f->herd_move_ticks = 0;
    f->herd_move_flag = 0;
    radius = rule->move_radius >> 1;
    if (radius != 0) {
        pharaoh_random_generator_advance(c->random);
        radius += (int32_t)(seed_1(c) & 0x7fffu) % radius;
    }
    pharaoh_random_generator_advance(c->random);
    f->herd_move_flag = (uint8_t)(c->random->values->random_1_15_bit & 7u);
    x = f->destination_x;
    y = f->destination_y;
    if (!roam_target(c, f, radius, 1, &x, &y)) return;
    if (!move_herd(c, f, id, x, y)) return;
    for (int32_t n = 0; n < 16; ++n) {
        const int32_t walker_id = f->member_ids[n];
        PharaohWalkerQueryRecord *w;
        if (walker_id <= 0) continue;
        w = &c->walkers[walker_id];
        switch (w->action_state) {
        case WalkerActionFighting: case WalkerActionDying: case 12: case 14: case 16: case 17: break;
        default:
            w->action_state = ACTION_HERD_MOVE;
            w->wait_ticks = 0;
            break;
        }
    }
}

void pharaoh_formation_herd_update(const PharaohArmyUpdateContext *c)
{
    const uint32_t difficulty = *c->difficulty & 0xffu;
    const PharaohArmyHerdRule *base = &c->herd_rules[difficulty];
    const PharaohArmyHerdRule *variant =
        &c->variant_rules[*c->herd_variant + (int32_t)difficulty * 2];
    const PharaohArmyPlayer *player = &c->players[*c->current_player];
    const bool fast_spawn = player->temple_complex_flag != 0 &&
        pharaoh_building_group_index(c->buildings, player->temple_complex_id) == 0 &&
        pharaoh_temple_upgrade_present(c->buildings, player->temple_complex_id, 2);

    for (int32_t id = 1; id <= LAST_FORMATION; ++id) {
        PharaohArmyFormation *f = &c->formations[id];
        if (f->state != STATE_IN_USE || f->is_legion != 0 || f->herd_kind == 0) continue;
        if (f->herd_kind == 1) update_variant_herd(c, f, id, variant);
        else update_herd(c, f, id, base, fast_spawn);
    }
}

void pharaoh_army_update_all(const PharaohArmyUpdateContext *c, int32_t mode)
{
    const PharaohArmyOperations *op = c->operations;
    op->calculate_legion_totals(c->user_data);
    op->calculate_figures(c->user_data);
    op->update_directions(c->user_data);
    op->decrease_walker_damage(c->user_data);
    if (mode == 0) op->update_monthly_morale(c->user_data);
    op->set_max_walkers(c->user_data);
    op->legion_update(c->user_data);
    pharaoh_formation_enemy_update(c);
    pharaoh_formation_herd_update(c);
}
