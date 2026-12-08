#ifndef PHARAOH_SCENARIO_SCENARIO_INIT_CUSTOM_H
#define PHARAOH_SCENARIO_SCENARIO_INIT_CUSTOM_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/city/labor_types.h"
#include "pharaoh/commerce/empire_city_init.h"
#include "pharaoh/map/road_network_types.h"

typedef struct PharaohScenarioPlayerRuntime {
    uint8_t reserved_0000[2];
    uint8_t player_active;
    uint8_t native_value_0003;
    union { uint8_t reserved_0004[8];
        struct { uint8_t allocation_native_04,allocation_reserved_id,allocation_native_06[6]; };
    };
    int32_t treasury;
    union { uint8_t reserved_0010[0x0c];
        struct { uint8_t health_native_10[8]; int32_t health_rating; };
    };
    uint32_t native_value_001c;
    uint8_t reserved_0020[4];
    int32_t population;
    uint8_t reserved_0028[4];
    int32_t school_age_population;
    int32_t academy_age_population;
    uint8_t reserved_0034[0x2778 - 0x34];
    union {
        struct {
            uint16_t exit_x, exit_y;
            int32_t exit_grid_offset;
            uint16_t quake_x, quake_y;
            int32_t quake_grid_offset;
        };
        /* Kingdom access consumes these signed WORD pairs as source/exit. */
        struct {
            int16_t kingdom_entry_x, kingdom_entry_y;
            int32_t kingdom_entry_tile;
            int16_t kingdom_exit_x, kingdom_exit_y;
            int32_t kingdom_exit_tile;
        };
    };
    uint8_t reserved_2788[0x28b6 - 0x2788];
    int16_t resource_permissions[36];
    uint8_t reserved_28fe[0x298c - 0x28fe];
    uint8_t food_known[9];
    uint8_t resource_known[36];
    uint8_t reserved_29b9[0x2b28 - 0x29b9];
    int32_t labor_available;
    PharaohLaborCategory labor_categories[10];
    int32_t labor_employed;
    int32_t labor_free_workers;
    int32_t unemployment_rate;
    uint8_t reserved_2c00[4];
    int32_t labor_unfilled;
    uint32_t wage_rate;
    uint8_t reserved_2c0c[8];
    uint32_t wages_current_year;
    uint8_t reserved_2c18[4];
    uint32_t wages_previous_year;
    uint8_t reserved_2c20[0x2c64 - 0x2c20];
    uint32_t trade_income_current_year;
    uint32_t trade_income_previous_year;
    uint32_t trade_expense_current_year;
    uint32_t trade_expense_previous_year;
    uint32_t interest_current_year;
    uint32_t interest_previous_year;
    uint8_t reserved_2c7c[4];
    uint32_t sundries_previous_year;
    uint32_t sundries_current_year;
    uint32_t construction_previous_year;
    uint32_t construction_current_year;
    uint32_t salary_previous_year;
    uint8_t reserved_2c94[4];
    int32_t salary;
    int32_t rank_clamped;
    uint32_t salary_current_year;
    uint8_t reserved_2ca4[0x2cbc - 0x2ca4];
    int32_t treasury_copy;
    union {
        uint8_t reserved_2cc0[0x1618];
        struct { uint8_t monument_native_2cc0[0x42d4-0x2cc0];
            int32_t monument_rating; };
    };
    int32_t kingdom_rating;
    uint8_t reserved_42dc[0x433a - 0x42dc];
    int16_t native_value_433a;
    uint8_t reserved_433c[0x444c - 0x433c];
    int32_t initial_rank;
    int32_t personal_savings;
    uint8_t reserved_4454[0x4460 - 0x4454];
    int16_t dock_building_ids[10];
    uint8_t reserved_4474[4];
    int16_t temple_complex_enabled;
    uint8_t reserved_447a[0x4488 - 0x447a];
    uint16_t native_value_4488;
    uint8_t reserved_448a[0x44ac - 0x448a];
    uint32_t native_value_44ac;
    uint8_t reserved_44b0[0x45cc - 0x44b0];
    int32_t effect_timer_45cc;
    uint8_t reserved_45d0[0x4630 - 0x45d0];
    uint32_t native_value_4630;
    union {
        uint8_t reserved_4634[0x46ac - 0x4634];
        struct {
            uint8_t access_native_4634[0x4674 - 0x4634];
            int32_t access_anchor_building_id;
            uint8_t access_native_4678[0x46ac - 0x4678];
        };
    };
    PharaohRoadNetworkRank largest_road_networks[PHARAOH_ROAD_NETWORK_RANKS];
    uint8_t reserved_46fc[0x4720 - 0x46fc];
    uint32_t tutorial_active_a;
    uint32_t tutorial_active_b;
    uint8_t reserved_4728[4];
    int32_t temple_complex_building_id;
    int32_t monument_definition_ids[3];
    int32_t monument_building_ids[3];
    uint8_t reserved_4748[0x47a8 - 0x4748];
    int32_t difficulty;
    uint8_t reserved_47ac[0x47b4 - 0x47ac];
    int32_t effect_timer_47b4;
    uint8_t reserved_47b8[0x4984 - 0x47b8];
    int16_t ra_trade_bonus_months;
    int16_t ra_trade_penalty_months;
    int16_t ra_trade_minor_penalty_months;
    uint8_t reserved_498a[0x49d8 - 0x498a];
} PharaohScenarioPlayerRuntime;

_Static_assert(offsetof(PharaohScenarioPlayerRuntime, native_value_0003) == 3 &&
    offsetof(PharaohScenarioPlayerRuntime, population) == 0x24 &&
    offsetof(PharaohScenarioPlayerRuntime, native_value_001c) == 0x1c &&
    offsetof(PharaohScenarioPlayerRuntime, dock_building_ids) == 0x4460 &&
    offsetof(PharaohScenarioPlayerRuntime, native_value_4488) == 0x4488 &&
    offsetof(PharaohScenarioPlayerRuntime, native_value_44ac) == 0x44ac &&
    offsetof(PharaohScenarioPlayerRuntime, effect_timer_45cc) == 0x45cc &&
    offsetof(PharaohScenarioPlayerRuntime, native_value_4630) == 0x4630 &&
    offsetof(PharaohScenarioPlayerRuntime, largest_road_networks) == 0x46ac &&
    offsetof(PharaohScenarioPlayerRuntime, monument_definition_ids) == 0x4730 &&
    offsetof(PharaohScenarioPlayerRuntime, monument_building_ids) == 0x473c &&
    offsetof(PharaohScenarioPlayerRuntime, effect_timer_47b4) == 0x47b4 &&
    offsetof(PharaohScenarioPlayerRuntime, resource_permissions) == 0x28b6 &&
    offsetof(PharaohScenarioPlayerRuntime, food_known) == 0x298c &&
    offsetof(PharaohScenarioPlayerRuntime, resource_known) == 0x2995 &&
    offsetof(PharaohScenarioPlayerRuntime, labor_available) == 0x2b28 &&
    offsetof(PharaohScenarioPlayerRuntime, labor_categories) == 0x2b2c &&
    offsetof(PharaohScenarioPlayerRuntime, labor_employed) == 0x2bf4 &&
    offsetof(PharaohScenarioPlayerRuntime, labor_free_workers) == 0x2bf8 &&
    offsetof(PharaohScenarioPlayerRuntime, unemployment_rate) == 0x2bfc &&
    offsetof(PharaohScenarioPlayerRuntime, labor_unfilled) == 0x2c04 &&
    offsetof(PharaohScenarioPlayerRuntime, wage_rate) == 0x2c08 &&
    offsetof(PharaohScenarioPlayerRuntime, wages_current_year) == 0x2c14 &&
    offsetof(PharaohScenarioPlayerRuntime, wages_previous_year) == 0x2c1c &&
    offsetof(PharaohScenarioPlayerRuntime, trade_income_current_year) == 0x2c64 &&
    offsetof(PharaohScenarioPlayerRuntime, construction_current_year) == 0x2c8c &&
    offsetof(PharaohScenarioPlayerRuntime, player_active) == 0x2 &&
    offsetof(PharaohScenarioPlayerRuntime, treasury) == 0xc &&
    offsetof(PharaohScenarioPlayerRuntime, salary_current_year) == 0x2ca0 &&
    offsetof(PharaohScenarioPlayerRuntime, ra_trade_bonus_months) == 0x4984 &&
    offsetof(PharaohScenarioPlayerRuntime, ra_trade_penalty_months) == 0x4986 &&
    offsetof(PharaohScenarioPlayerRuntime, ra_trade_minor_penalty_months) == 0x4988 &&
    sizeof(PharaohScenarioPlayerRuntime) == 0x49d8, "native player resource fields");

typedef void (*PharaohScenarioInitStep)(void *user_data);

typedef struct PharaohScenarioInitCustomContext {
    void *user_data;
    int32_t *current_player; /* 0x00EAAC28 */
    PharaohScenarioInitStep load_map; /* 0x004DE600 */
    void (*normalize_scenario_data)(void *user_data, const void *source,
        void *destination, uint32_t byte_count); /* 0x0040F860 */
    void *scenario_data; /* 0x007848D8 */
    const uint32_t *editor_mode; /* 0x00605A3C */
    int16_t *river_entry_exit; /* 0x00784C8C */
    void (*set_river_entry)(void *user_data, int16_t x, int16_t y,
        int32_t enabled); /* 0x004BBD40 */
    PharaohScenarioInitStep post_load_steps[4]; /* 0x005178B0 0x00517370 0x00517660 0x005178E0 */
    uint16_t *exit_coordinates; /* 0x00784C64 */
    uint16_t *quake_coordinates; /* 0x00784C68 */
    const uint32_t *map_width; /* 0x00BCA2D0 */
    const uint32_t *map_height; /* 0x00BCA2D4 */
    const uint32_t *map_grid_start; /* 0x00BCA2D8 */
    PharaohScenarioPlayerRuntime *players; /* 0x00EA1870 */
    PharaohEmpireCityInitContext *empire_city_init;
    const uint32_t *difficulty_index; /* 0x00E39080 */
    const int32_t *difficulty_percentages; /* 0x005D1960 */
    const int32_t *initial_funds; /* 0x007848F8 */
    const int16_t *scenario_start_year; /* 0x007848D8 */
    const int16_t *scenario_climate; /* 0x007848DC */
    const uint32_t *housing_goal_enabled; /* 0x00784C48 */
    const int32_t *housing_goal_years; /* 0x00784C4C */
    const uint32_t *monument_goal_enabled; /* 0x00784C50 */
    const int32_t *monument_goal_years; /* 0x00784C54 */
    int32_t *current_year; /* 0x0078D7BC */
    int32_t *maximum_year; /* 0x0078D7B8 */
    int32_t *current_climate; /* 0x00784F10 */
    PharaohScenarioInitStep reset_scenario_records; /* 0x00444B10 */
    const int16_t *scroll_by_climate; /* 0x007843D8 */
    uint32_t scroll_climate_stride;
    int32_t *scroll_x; /* 0x00775910 */
    int32_t *scroll_y; /* 0x0077590C */
    PharaohScenarioInitStep final_steps[3]; /* 0x00442800 0x00404350 0x004051A0 */
} PharaohScenarioInitCustomContext;

void pharaoh_scenario_init_custom(PharaohScenarioInitCustomContext *context);

#endif
