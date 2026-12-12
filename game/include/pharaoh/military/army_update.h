#ifndef PHARAOH_MILITARY_ARMY_UPDATE_H
#define PHARAOH_MILITARY_ARMY_UPDATE_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/building/type_queries.h"
#include "pharaoh/core/crt_random.h"
#include "pharaoh/editor/validation.h"
#include "pharaoh/events/event_queries.h"
#include "pharaoh/map/animal_routing.h"
#include "pharaoh/runtime/random_generator.h"
#include "pharaoh/walker/create.h"
#include "pharaoh/walker/record_queries.h"

enum { PHARAOH_ARMY_FORMATION_COUNT = 50 };

/* Native formation record (0x00BCB9C8, stride 0x90) as used by the enemy
 * army and herd updates. */
typedef struct PharaohArmyFormation {
    uint8_t state;                          /* 0x00 */
    uint8_t reserved_001[3];
    int16_t walker_type;                    /* 0x04 */
    int16_t building_id;                    /* 0x06 */
    int16_t member_ids[16];                 /* 0x08 */
    uint8_t member_count;                   /* 0x28 */
    uint8_t maximum_walkers;                /* 0x29 */
    int16_t layout;                         /* 0x2A */
    uint8_t reserved_02c[2];
    int16_t x, y;                           /* 0x2E */
    int16_t order_x, order_y;               /* 0x32: the standard's ordered tile */
    int16_t home_x, home_y;                 /* 0x36 */
    int16_t destination_x, destination_y;   /* 0x3A */
    int16_t destination_building_id;        /* 0x3E */
    int16_t standard_walker_id;             /* 0x40: the legion's standard (walker type 14) */
    uint8_t is_legion;                      /* 0x42 */
    uint8_t reserved_043;
    int16_t attack_type;                    /* 0x44 */
    uint8_t reserved_046[2];
    int16_t has_military_training;          /* 0x48: raises the morale cap (004B7B50) */
    uint8_t reserved_04a[4];
    int16_t wait_ticks;                     /* 0x4E */
    int16_t recent_fight;                   /* 0x50 */
    int16_t duration_advance;               /* 0x52 */
    union { int16_t duration_regroup, herd_move_ticks; }; /* 0x54 */
    int16_t duration_halt;                  /* 0x56 */
    int16_t enemy_legion_index;             /* 0x58 */
    uint8_t reserved_05a[2];
    int16_t missile_fired;                  /* 0x5C */
    int16_t missile_attack_timeout;         /* 0x5E */
    int16_t missile_attack_formation_id;    /* 0x60 */
    uint8_t reserved_062[4];
    uint8_t months_low_morale;              /* 0x66 */
    uint8_t reserved_067;
    uint8_t ticks_without_target;           /* 0x68 */
    uint8_t herd_kind;                      /* 0x69 */
    uint8_t invasion_kind;                  /* 0x6A */
    uint8_t direction;                      /* 0x6B: facing set by the melee step */
    uint8_t reserved_06c[4];
    /* 0x70: direction update countdown (004B8130). Nothing sets it; the soldier
       image 0048E9E0 still reads it as a standing facing below 8. */
    uint8_t direction_delay;
    uint8_t orientation;                    /* 0x71 */
    uint8_t reserved_072;
    uint8_t months_very_low_morale;         /* 0x73 */
    uint8_t herd_action;                    /* 0x74 */
    uint8_t herd_spawn_ticks;               /* 0x75 */
    uint8_t herd_move_flag;                 /* 0x76 */
    uint8_t layout_toggled;                 /* 0x77: the legion button flips it and picks layout 2 or 1 (00406866) */
    int16_t invasion_id;                    /* 0x78 */
    uint8_t reserved_07a[4];
    int16_t move_order_active;              /* 0x7E: set by the move order 004B6A40 */
    int16_t move_order_ticks;               /* 0x80: clears the order after 2000 ticks */
    int16_t minimap_status;                 /* 0x82 */
    int32_t ship_walker_id;                 /* 0x84: transport boat carrying the legion */
    int16_t invasion_sequence;              /* 0x88 */
    uint8_t reserved_08a[2];
    int32_t target_formation_id;            /* 0x8C */
} PharaohArmyFormation;

_Static_assert(sizeof(PharaohArmyFormation) == 0x90 &&
    offsetof(PharaohArmyFormation, member_ids) == 0x08 &&
    offsetof(PharaohArmyFormation, member_count) == 0x28 &&
    offsetof(PharaohArmyFormation, layout) == 0x2a &&
    offsetof(PharaohArmyFormation, x) == 0x2e &&
    offsetof(PharaohArmyFormation, order_x) == 0x32 &&
    offsetof(PharaohArmyFormation, has_military_training) == 0x48 &&
    offsetof(PharaohArmyFormation, direction) == 0x6b &&
    offsetof(PharaohArmyFormation, direction_delay) == 0x70 &&
    offsetof(PharaohArmyFormation, move_order_active) == 0x7e &&
    offsetof(PharaohArmyFormation, ship_walker_id) == 0x84 &&
    offsetof(PharaohArmyFormation, home_x) == 0x36 &&
    offsetof(PharaohArmyFormation, destination_x) == 0x3a &&
    offsetof(PharaohArmyFormation, destination_building_id) == 0x3e &&
    offsetof(PharaohArmyFormation, is_legion) == 0x42 &&
    offsetof(PharaohArmyFormation, wait_ticks) == 0x4e &&
    offsetof(PharaohArmyFormation, duration_regroup) == 0x54 &&
    offsetof(PharaohArmyFormation, enemy_legion_index) == 0x58 &&
    offsetof(PharaohArmyFormation, missile_fired) == 0x5c &&
    offsetof(PharaohArmyFormation, missile_attack_formation_id) == 0x60 &&
    offsetof(PharaohArmyFormation, months_low_morale) == 0x66 &&
    offsetof(PharaohArmyFormation, herd_kind) == 0x69 &&
    offsetof(PharaohArmyFormation, orientation) == 0x71 &&
    offsetof(PharaohArmyFormation, herd_action) == 0x74 &&
    offsetof(PharaohArmyFormation, invasion_id) == 0x78,
    "army formation view must keep the native offsets");
_Static_assert(offsetof(PharaohArmyFormation, minimap_status) == 0x82,
    "native minimap formation status");
_Static_assert(offsetof(PharaohArmyFormation, target_formation_id) == 0x8c,
    "native combat target formation");
_Static_assert(offsetof(PharaohScenarioEvent, data.invasion_data.ignore_soldiers) == 0x4a,
    "invasion army data must start at native offset 0x3A");

/* Herd difficulty rule (0x005E4C20 by difficulty, 0x005E4CB0 by variant +
 * difficulty * 2), stride 0x30. */
typedef struct PharaohArmyHerdRule {
    int32_t walker_type;      /* 0x00 */
    uint8_t reserved_04[4];
    int32_t maximum_walkers;  /* 0x08 */
    uint8_t no_respawn;       /* 0x0C: no spawning once the herd is empty */
    uint8_t reserved_0d[3];
    int32_t spawn_delay;      /* 0x10 */
    int32_t move_delay;       /* 0x14 */
    int32_t move_radius;      /* 0x18 */
    uint8_t reserved_1c[0x14];
} PharaohArmyHerdRule;
_Static_assert(sizeof(PharaohArmyHerdRule) == 0x30 &&
    offsetof(PharaohArmyHerdRule, spawn_delay) == 0x10,
    "herd rule must keep the native 48-byte layout");

/* Player record fields read here (0x00EA1870 + player * 0x49D8). */
typedef struct PharaohArmyPlayer {
    uint8_t reserved_0000[0x4478];
    int16_t temple_complex_flag;   /* 0x4478 */
    uint8_t reserved_447a[0x4678 - 0x447a];
    int32_t soldiers;              /* 0x4678 */
    uint8_t reserved_467c[0x472c - 0x467c];
    int32_t temple_complex_id;     /* 0x472C */
    uint8_t reserved_4730[0x49d8 - 0x4730];
} PharaohArmyPlayer;
_Static_assert(sizeof(PharaohArmyPlayer) == 0x49d8 &&
    offsetof(PharaohArmyPlayer, soldiers) == 0x4678 &&
    offsetof(PharaohArmyPlayer, temple_complex_id) == 0x472c,
    "army player view must keep the native offsets");

/* Clean owners with normalized or wide contracts, bound by the host. */
typedef struct PharaohArmyOperations {
    void (*update_soldier_strength)(void *user_data);                    /* 0x004BA090 */
    int32_t (*maximum_soldier_strength)(void *user_data,
        int32_t x, int32_t y, int32_t radius);                           /* 0x004BA290 */
    uint8_t (*set_enemy_target_building)(void *user_data, int32_t id);   /* 0x004BA3B0 */
    void (*reset_enemy_walkers)(void *user_data, int32_t id);            /* 0x004BA040 */
    void (*set_enemies_fleeing)(void *user_data);                        /* 0x004B9F90 */
    void (*set_enemy_destination)(void *user_data, int32_t id);          /* 0x004BA690 */
    int32_t (*enemy_move_to)(void *user_data, int32_t id,
        int32_t x, int32_t y);                                           /* 0x004BA7E0 */
    /* 0x004B7790 children, in native order. */
    void (*calculate_legion_totals)(void *user_data);                    /* 0x004B77D0 */
    void (*calculate_figures)(void *user_data);                          /* 0x004B7C80 */
    void (*update_directions)(void *user_data);                          /* 0x004B8130 */
    void (*decrease_walker_damage)(void *user_data);                     /* 0x004B7920 */
    void (*update_monthly_morale)(void *user_data);                      /* 0x004B79F0 */
    void (*set_max_walkers)(void *user_data);                            /* 0x004B8080 */
    void (*legion_update)(void *user_data);                              /* 0x004B8B20 */
} PharaohArmyOperations;

typedef struct PharaohArmyUpdateContext {
    PharaohArmyFormation *formations;         /* 0x00BCB9C8 */
    PharaohWalkerQueryRecord *walkers;        /* 0x00BCD5F8 */
    int16_t *slot_walkers;                    /* 0x004B3250 slot links */
    PharaohScenarioEvent *events;             /* 0x00785D74 */
    const int32_t *event_count;               /* 0x00785D70 */
    uint8_t *invasion_search_flag;  /* 0x0078A634 */
    int32_t *current_event_index;   /* 0x005D9A40 */
    const PharaohArmyPlayer *players;         /* 0x00EA1870 */
    const uint32_t *current_player;           /* 0x00EAAC28 */
    const int32_t *formation_totals;          /* 0x00D05630..0x00D0563C */
    int32_t *soldier_strength_ticks;          /* 0x00D0562C */
    const int32_t *map_result_x, *map_result_y;   /* 0x00D3B4E4 / 0x00D3B4E0 */
    const int32_t *move_result_x, *move_result_y; /* 0x00BCB9A8 / 0x00BCB9A4 */
    const int32_t (*regroup_offsets)[2];      /* 0x005DCB1C [layout][4][20] */
    const PharaohAnimalRoutingContext *routing;
    /* Herds 0x004B92E0. */
    const uint32_t *difficulty;               /* 0x00784CB0 (low byte) */
    const int16_t *herd_variant;              /* 0x00784B94 */
    const PharaohArmyHerdRule *herd_rules;    /* 0x005E4C20 */
    const PharaohArmyHerdRule *variant_rules; /* 0x005E4CB0 */
    const int32_t (*spawn_offsets)[2];        /* 0x005CDB78, 16 tiles */
    const int32_t (*spawn_offsets_alt)[2];    /* 0x005CD978, 16 tiles */
    const PharaohBuildingTypeRecord *buildings;
    const uint32_t *terrain;
    const int16_t *building_grid;             /* 0x00B4E6FC */
    const int32_t *grid_origin;               /* 0x00BCA2D8 */
    const PharaohEditorTerrainKindContext *terrain_kind;
    const PharaohRandomGeneratorContext *random;
    PharaohCrtRandom *crt_random; /* 0x00604950 */
    PharaohWalkerCreateContext *walker_create;
    const PharaohArmyOperations *operations;
    void *user_data;
} PharaohArmyUpdateContext;

/* 0x004B8CF0: invading army formations (advance/regroup/halt cycle). */
void pharaoh_formation_enemy_update(const PharaohArmyUpdateContext *c);
/* 0x004B92E0: herd spawning and roaming. */
void pharaoh_formation_herd_update(const PharaohArmyUpdateContext *c);
/* 0x004B7790: army tick; mode 0 also runs the monthly morale update. */
void pharaoh_army_update_all(const PharaohArmyUpdateContext *c, int32_t mode);

#endif
