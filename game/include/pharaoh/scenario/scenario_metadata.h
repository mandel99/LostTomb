#ifndef PHARAOH_SCENARIO_SCENARIO_METADATA_H
#define PHARAOH_SCENARIO_SCENARIO_METADATA_H

#include <stddef.h>
#include <stdint.h>

/* Qualified fields in saved-scene metadata chunk 75. Unnamed bytes remain
 * serialized scenario data until their consumers establish a typed owner. */
typedef struct PharaohScenarioMetadata {
    int16_t start_year;                     /* 007848D8 */
    uint8_t reserved_0002[0x04 - 0x02];
    int16_t environment;                    /* 007848DC, the map's empire file slot (0x00784F10 copy) */
    uint8_t reserved_0006[0x0a - 0x06];
    uint16_t god_status[5];                 /* 007848E2, the gods window's first column */
    uint8_t reserved_0014[0x20 - 0x14];
    int32_t initial_funds;                  /* 007848F8 */
    int16_t enemy_kind;                     /* 007848FC */
    uint8_t reserved_0026[0x2c - 0x26];
    int32_t map_width, map_height;          /* 00784904, 00784908 */
    int32_t map_grid_start, map_grid_border; /* 0078490C, 00784910 */
    char title[0x40];                       /* 00784914, text field 5 */
    uint8_t reserved_007c[0x286 - 0x7c];
    int16_t brief_image;                    /* 00784B5E, 0..26 */
    int16_t kingdom_fixed;                  /* 00784B60 */
    int16_t initial_rank;                   /* 00784B62, a text 32 rank */
    int16_t short_entry_x[4];
    int16_t short_entry_y[4];
    int16_t fishing_point_x[8];             /* 00784B74 */
    int16_t fishing_point_y[8];             /* 00784B84 */
    int16_t predator_variant;               /* 00784B94 */
    uint8_t reserved_02be[0x2e8 - 0x2be];
    int32_t invasion_point_x[8];            /* 00784BC0 */
    int32_t invasion_point_y[8];            /* 00784BE0 */
    uint8_t reserved_0328[0x34c - 0x328];
    int32_t rating_goals[4],house_goal,house_level; /* 00784C34 houses wanted of level 00784C38 */
    uint8_t rating_goal_enabled[4];
    uint8_t reserved_368[0x370 - 0x368];
    int32_t survival_mode, survival_years;  /* 00784C48 */
    int32_t deadline_mode, deadline_years;  /* 00784C50 */
    int32_t population_goal_enabled,population_goal;
    int16_t land_entry_x, land_entry_y;     /* 00784C60 */
    int16_t land_exit_x, land_exit_y;       /* 00784C64 */
    int16_t quake_x, quake_y;               /* 00784C68, also the invasion entry */
    uint8_t reserved_394[0x3b4 - 0x394];
    int16_t river_entry_x, river_entry_y;   /* 00784C8C */
    int16_t river_exit_x, river_exit_y;     /* 00784C90 */
    int32_t bailout_amount;                 /* 00784C94 */
    int32_t rating_milestone_years[3];
    int32_t hut_image, meeting_image, crops_image; /* 00784CA4 */
    union {
        int32_t saved_difficulty;           /* 00784CB0 */
        struct { uint8_t difficulty_level, scenario_flag; };
    };
    int32_t empire_expanded;                /* 00784CB4, the empire objects' second positions apply */
    uint8_t reserved_3e0[0x3e4 - 0x3e0];
    uint8_t monument_era;                   /* 00784CBC, a text 311 era */
    uint8_t open_play;                      /* 00784CBD */
    uint8_t open_play_scenario_id;          /* 00784CBE, the win criteria's open play number */
    uint8_t reserved_3e7;
    int32_t wide_entry_x[4];
    int32_t wide_entry_y[4];
    uint16_t allowed_buildings[100];        /* 00784CE0, the first 50 set by default */
    uint8_t reserved_04d0[0x4d8 - 0x4d0];
    uint16_t temple_complexes[5];           /* 00784DB0, the gods window's second column */
    uint8_t reserved_04e2[0x4ec - 0x4e2];
    int32_t sea_landing_x[3];               /* 00784DC4 */
    int32_t sea_landing_y[3];               /* 00784DD0 */
    int32_t debt_interest_rate;             /* 00784DDC */
    int16_t goal_definition_ids[3];
    uint8_t reserved_50e[0x510 - 0x50e];
    int32_t monument_required_amounts[36];  /* 00784DE8, the provisions a monument needs */
    int32_t monument_stored_amounts[36];    /* 00784E78, the provisions delivered */
    int32_t current_pharaoh;                /* 00784F08, a text 151 entry */
    int32_t player_title;                   /* 00784F0C, a text 0x98 entry */
} PharaohScenarioMetadata;

_Static_assert(offsetof(PharaohScenarioMetadata, environment) == 0x04 &&
    offsetof(PharaohScenarioMetadata, god_status) == 0x0a &&
    offsetof(PharaohScenarioMetadata, initial_funds) == 0x20 &&
    offsetof(PharaohScenarioMetadata, enemy_kind) == 0x24 &&
    offsetof(PharaohScenarioMetadata, map_width) == 0x2c &&
    offsetof(PharaohScenarioMetadata, map_height) == 0x30 &&
    offsetof(PharaohScenarioMetadata, map_grid_start) == 0x34 &&
    offsetof(PharaohScenarioMetadata, map_grid_border) == 0x38 &&
    offsetof(PharaohScenarioMetadata, title) == 0x3c &&
    offsetof(PharaohScenarioMetadata, brief_image) == 0x286 &&
    offsetof(PharaohScenarioMetadata, kingdom_fixed) == 0x288 &&
    offsetof(PharaohScenarioMetadata, initial_rank) == 0x28a &&
    offsetof(PharaohScenarioMetadata, short_entry_x) == 0x28c &&
    offsetof(PharaohScenarioMetadata, short_entry_y) == 0x294 &&
    offsetof(PharaohScenarioMetadata, fishing_point_x) == 0x29c &&
    offsetof(PharaohScenarioMetadata, fishing_point_y) == 0x2ac &&
    offsetof(PharaohScenarioMetadata, predator_variant) == 0x2bc &&
    offsetof(PharaohScenarioMetadata, invasion_point_x) == 0x2e8 &&
    offsetof(PharaohScenarioMetadata, invasion_point_y) == 0x308 &&
    offsetof(PharaohScenarioMetadata, rating_goals) == 0x34c &&
    offsetof(PharaohScenarioMetadata, house_goal) == 0x35c &&
    offsetof(PharaohScenarioMetadata, rating_goal_enabled) == 0x364 &&
    offsetof(PharaohScenarioMetadata, survival_mode) == 0x370 &&
    offsetof(PharaohScenarioMetadata, deadline_mode) == 0x378 &&
    offsetof(PharaohScenarioMetadata, population_goal_enabled) == 0x380 &&
    offsetof(PharaohScenarioMetadata, land_entry_x) == 0x388 &&
    offsetof(PharaohScenarioMetadata, land_exit_x) == 0x38c &&
    offsetof(PharaohScenarioMetadata, quake_x) == 0x390 &&
    offsetof(PharaohScenarioMetadata, river_entry_x) == 0x3b4 &&
    offsetof(PharaohScenarioMetadata, river_exit_x) == 0x3b8 &&
    offsetof(PharaohScenarioMetadata, bailout_amount) == 0x3bc &&
    offsetof(PharaohScenarioMetadata, rating_milestone_years) == 0x3c0 &&
    offsetof(PharaohScenarioMetadata, hut_image) == 0x3cc &&
    offsetof(PharaohScenarioMetadata, saved_difficulty) == 0x3d8 &&
    offsetof(PharaohScenarioMetadata, scenario_flag) == 0x3d9 &&
    offsetof(PharaohScenarioMetadata, empire_expanded) == 0x3dc &&
    offsetof(PharaohScenarioMetadata, monument_era) == 0x3e4 &&
    offsetof(PharaohScenarioMetadata, open_play) == 0x3e5 &&
    offsetof(PharaohScenarioMetadata, open_play_scenario_id) == 0x3e6 &&
    offsetof(PharaohScenarioMetadata, allowed_buildings) == 0x408 &&
    offsetof(PharaohScenarioMetadata, temple_complexes) == 0x4d8 &&
    offsetof(PharaohScenarioMetadata, debt_interest_rate) == 0x504 &&
    offsetof(PharaohScenarioMetadata, wide_entry_x) == 0x3e8 &&
    offsetof(PharaohScenarioMetadata, wide_entry_y) == 0x3f8 &&
    offsetof(PharaohScenarioMetadata, sea_landing_x) == 0x4ec &&
    offsetof(PharaohScenarioMetadata, sea_landing_y) == 0x4f8 &&
    offsetof(PharaohScenarioMetadata, goal_definition_ids) == 0x508 &&
    offsetof(PharaohScenarioMetadata, monument_required_amounts) == 0x510 &&
    offsetof(PharaohScenarioMetadata, monument_stored_amounts) == 0x5a0 &&
    offsetof(PharaohScenarioMetadata, current_pharaoh) == 0x630 &&
    offsetof(PharaohScenarioMetadata, player_title) == 0x634 &&
    sizeof(PharaohScenarioMetadata) == 0x638,
    "native scenario metadata fields");

#endif
