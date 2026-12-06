#ifndef PHARAOH_MILITARY_NAVAL_BEHAVIOR_H
#define PHARAOH_MILITARY_NAVAL_BEHAVIOR_H

#include <stddef.h>
#include <stdint.h>

typedef struct PharaohNavalWalker {
    int32_t type, state, action_state, action_before_attack;
    int32_t direction, previous_direction, secondary_action;
    int32_t x, y, destination_x, destination_y, source_x, source_y;
    int32_t patrol_x, patrol_y, landing_x, landing_y, grid_offset;
    int32_t wait_ticks, missile_ticks, attack_image_offset, animation_frame;
    int32_t movement_phase, target_id, ram_cooldown, straight_run_tiles;
    int32_t ram_damage_fast, ram_damage_slow, hit_points, max_hit_points;
    int32_t formation_id, invasion_nation, invasion_soldiers;
    int32_t invasion_formation_param, invasion_event_id, leave_month;
    uint8_t troops_on_board, ghost, boat;
} PharaohNavalWalker;

typedef struct PharaohNavalRules {
    int32_t alive, corpse, direction_destination, direction_reroute, direction_lost;
    int32_t direction_count, direction_top_left, direction_left;
    int32_t mode_waiting, mode_sailing, mode_follow, mode_patrol;
    int32_t transport_waiting, transport_moving, transport_evading, transport_idle;
    int32_t transport_landing, transport_leaving;
    int32_t warship_waiting, warship_ramming, warship_attacking, warship_moving;
    int32_t warship_evading, warship_patrolling, warship_leaving;
    int32_t warship_hunting, warship_docked, warship_going_to_dock;
    int32_t ram_cooldown, evade_ticks, evade_range, attack_ticks, target_check_ticks;
    int32_t patrol_base_ticks, patrol_random_ticks, damaged_percent;
    int32_t stay_months, months_per_year, move_cautious, move_straight;
    int32_t grid_size, warship_type, docked_target_reduction;
    int32_t landing_wait, egyptian_transport_evade_wait;
    int32_t formation_size, wait_slots, wait_step, last_invasion_id_max;
    int32_t nation_egyptian, nation_bedouin, layout_double_line, layout_mob;
    int32_t nation_types[3][3];
    int32_t terrain_tree, terrain_rock, terrain_elevation, terrain_water;
    int32_t terrain_road, terrain_building, terrain_canal, terrain_wall, terrain_gatehouse;
} PharaohNavalRules;

typedef struct PharaohNavalContext {
    PharaohNavalWalker *walkers;
    size_t walker_count;
    const PharaohNavalRules *rules;
    int32_t current_id, game_month, random_value, invasion_last_id;
    int32_t river_entry_x, river_entry_y, river_exit_x, river_exit_y;
    int32_t landing_x[3], landing_y[3];
    int32_t (*walker_speed)(void *, int32_t);
    int32_t (*missile_range)(void *, int32_t);
    int32_t (*missile_delay)(void *, int32_t);
    int32_t (*fast_run_limit)(void *, int32_t);
    int32_t (*invasion_percentage)(void *, int32_t);
    int32_t (*percentage_count)(void *, int32_t, int32_t);
    int32_t (*find_ram_target)(void *, int32_t);
    int32_t (*find_closest)(void *, int32_t, int32_t, int32_t);
    int32_t (*find_enemy)(void *, int32_t, int32_t);
    int32_t (*general_direction)(void *, int32_t, int32_t, int32_t, int32_t);
    int32_t (*maximum_distance)(void *, int32_t, int32_t, int32_t, int32_t);
    int32_t (*ram_divisor)(void *, int32_t, int32_t);
    uint32_t (*terrain_at)(void *, int32_t, int32_t);
    int32_t (*ship_is_docked)(void *, int32_t);
    void (*move_ship)(void *, int32_t, int32_t);
    void (*move_ticks)(void *, int32_t, int32_t);
    void (*remove_route)(void *, int32_t);
    void (*pick_escape)(void *, int32_t, int32_t, int32_t *, int32_t *);
    void (*nearest_free_land)(void *, int32_t *, int32_t *);
    void (*water_find_free_tile)(void *, int32_t *, int32_t *);
    void (*destroy_building)(void *, int32_t, int32_t);
    void (*landing_message)(void *, int32_t, int32_t);
    void (*play_ram_sound)(void *, int32_t);
    void (*explosion)(void *, int32_t, int32_t);
    void (*shoot)(void *, int32_t, int32_t, int32_t);
    void (*sink)(void *, int32_t);
    void (*transport_wait)(void *, int32_t, int32_t *);
    void (*transport_move)(void *, int32_t, int32_t *);
    void (*warship_wait)(void *, int32_t, int32_t *);
    void (*warship_move)(void *, int32_t, int32_t *);
    void (*warship_attack)(void *, int32_t, int32_t *);
    void (*warship_leave)(void *, int32_t, int32_t *);
    void (*warship_shoot)(void *, int32_t);
    void (*start_enemy)(void *, int32_t, int32_t);
    int32_t (*start_egyptian)(void *, int32_t);
    void (*reroute_tick)(void *, int32_t);
    void (*set_enemy_image)(void *, int32_t, int32_t);
    void (*set_egyptian_image)(void *, int32_t, int32_t);
    int32_t (*create_formation)(void *, int32_t, int32_t, int32_t, int32_t,
        int32_t, int32_t, int32_t, int32_t);
    void (*create_soldier)(void *, int32_t, int32_t, int32_t, int32_t, int32_t);
    void *user_data;
} PharaohNavalContext;

void pharaoh_enemy_transport_unload(PharaohNavalContext *, int32_t, int32_t, int32_t);
void pharaoh_enemy_transport_go_to_landing(PharaohNavalContext *, int32_t, int32_t *);
void pharaoh_enemy_transport_go_away(PharaohNavalContext *, int32_t);
void pharaoh_enemy_transport_evade(PharaohNavalContext *, int32_t, int32_t *);
void pharaoh_enemy_transport_action(PharaohNavalContext *);
void pharaoh_egyptian_transport_action(PharaohNavalContext *);
void pharaoh_enemy_warship_ram(PharaohNavalContext *, int32_t, int32_t *);
void pharaoh_enemy_warship_evade(PharaohNavalContext *, int32_t, int32_t *);
void pharaoh_enemy_warship_patrol(PharaohNavalContext *, int32_t, int32_t *);
void pharaoh_enemy_warship_action(PharaohNavalContext *);
void pharaoh_egyptian_warship_action(PharaohNavalContext *);
void pharaoh_warship_move_to_attack(PharaohNavalContext *, int32_t, int32_t *);
void pharaoh_warship_sail_to_destination(PharaohNavalContext *, int32_t, int32_t *);
void pharaoh_warship_evade(PharaohNavalContext *, int32_t, int32_t *);
void pharaoh_warship_attack_ship(PharaohNavalContext *, int32_t, int32_t *);

#endif
