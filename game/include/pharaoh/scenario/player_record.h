#ifndef PHARAOH_SCENARIO_PLAYER_RECORD_H
#define PHARAOH_SCENARIO_PLAYER_RECORD_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/city/labor_types.h"
#include "pharaoh/map/road_network_types.h"

/* The saved chunk of 0x00EA1870 holds this many player records. */
#define PHARAOH_SAVED_PLAYER_RECORDS 2

/* Byte counters of the player record, counted by 0x004B7C80 (legions) and
   the naval walkers (warships). */
typedef enum PharaohPlayerMilitaryCount {
    PHARAOH_PLAYER_COUNT_LEGIONS_READY_ON_SHIP = 0,
    PHARAOH_PLAYER_COUNT_LEGIONS_READY_ON_LAND = 1,
    PHARAOH_PLAYER_COUNT_WARSHIPS = 3,          /* walker kind 78 */
    PHARAOH_PLAYER_COUNT_WARSHIPS_READY = 4,
    PHARAOH_PLAYER_COUNT_LEGIONS_ON_SHIP = 5,
    PHARAOH_PLAYER_COUNT_LEGIONS_ON_LAND = 6,
    PHARAOH_PLAYER_COUNT_LEGIONS = 7,
    PHARAOH_PLAYER_COUNT_LEGIONS_READY = 8,
    PHARAOH_PLAYER_COUNT_SOLDIERS = 10,
    PHARAOH_PLAYER_MILITARY_COUNTS = 11
} PharaohPlayerMilitaryCount;

/* One player (city) record of the native array 0x00EA1870, stride 0x49D8.
   Every field the reconstruction reads is named here; the reserved arrays
   are bytes no translated code touches yet. */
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
    uint8_t reserved_0034[0x2708 - 0x0034];
    int32_t population_in_poor_housing; /* a share above 95% lowers prosperity */
    int32_t population_in_fine_housing; /* a share above 10% raises prosperity */
    uint8_t reserved_2710[0x2778 - 0x2710];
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
    uint8_t reserved_28fe[0x2970 - 0x28fe];
    int32_t health_advisor_figure; /* number on the health advisor line 61 */
    int32_t prosperity_supply_level; /* 0 or 1 lowers prosperity */
    uint8_t reserved_2978[0x298c - 0x2978];
    uint8_t food_known[9];
    uint8_t resource_known[36];
    uint8_t reserved_29b9[0x2b28 - 0x29b9];
    int32_t labor_available;
    PharaohLaborCategory labor_categories[10];
    int32_t labor_employed;
    int32_t labor_free_workers;
    int32_t unemployment_rate;
    uint8_t reserved_2c00[0x2c04 - 0x2c00];
    int32_t labor_unfilled;
    uint32_t wage_rate;
    int32_t wage_rate_kingdom;
    uint8_t reserved_2c10[0x2c14 - 0x2c10];
    uint32_t wages_current_year;
    uint32_t wages_expense_current_year; /* finance expense copy */
    uint32_t wages_previous_year;
    uint8_t reserved_2c20[0x2c4c - 0x2c20];
    uint32_t taxes_current_year;
    uint32_t taxes_previous_year;
    uint8_t reserved_2c54[0x2c64 - 0x2c54];
    uint32_t trade_income_current_year;
    uint32_t trade_income_previous_year;
    uint32_t trade_expense_current_year;
    uint32_t trade_expense_previous_year;
    uint32_t interest_current_year;
    uint32_t interest_previous_year;
    uint32_t interest_expense_current_year; /* finance expense copy */
    uint32_t sundries_previous_year;
    uint32_t sundries_current_year;
    uint32_t construction_previous_year;
    uint32_t construction_current_year;
    uint32_t salary_previous_year;
    uint32_t salary_expense_current_year; /* finance expense copy */
    int32_t salary;
    int32_t rank_clamped; /* salary rank of the kingdom explanation */
    uint32_t salary_current_year;
    uint32_t income_previous_year;
    uint32_t income_current_year;
    uint32_t expenses_previous_year;
    uint32_t expenses_current_year;
    int32_t net_previous_year;
    int32_t net_current_year;
    int32_t treasury_copy;
    int32_t balance_current_year;
    uint8_t reserved_2cc4[0x42cc - 0x2cc4];
    int32_t culture_rating;
    int32_t prosperity_rating;
    int32_t monument_rating;
    int32_t kingdom_rating;
    int32_t peace_rating;
    int32_t gold_delivered;
    int32_t prosperity_trend;
    uint8_t reserved_42e8[0x42fc - 0x42e8];
    int32_t kingdom_year_counter_a; /* cleared each year by 0x0046E930 */
    int32_t kingdom_year_counter_b;
    uint8_t reserved_4304[0x430c - 0x4304];
    int32_t houses_missing_more_entertainment;
    int32_t houses_missing_more_education;
    int32_t houses_missing_education;
    int32_t education_advice_first;
    int32_t education_advice_second;
    uint8_t reserved_4320[0x4324 - 0x4320];
    int32_t houses_missing_dentist;
    int32_t houses_missing_courthouse;
    uint8_t reserved_432c[0x433a - 0x432c];
    int16_t sphinx_stage;
    int32_t houses_missing_health;
    uint8_t reserved_4340[0x4344 - 0x4340];
    int32_t health_advice_second; /* health advisor alternate text, demand 2 */
    int32_t health_advice_first; /* health advisor alternate text, demand 1 */
    int32_t health_advice_third; /* health advisor alternate text, demand 3 */
    int32_t houses_missing_religion;
    int32_t houses_missing_second_religion;
    int32_t houses_missing_third_religion;
    int32_t religion_advice_flag;
    int32_t venue_shows[4][2]; /* booth, bandstand, pavilion, senet house: [0] shows */
    int32_t entertainment_advice_mode;
    int32_t entertainment_advice_flag;
    int32_t houses_missing_entertainment;
    uint8_t reserved_438c[0x4390 - 0x438c];
    int8_t god_moods[5];
    uint8_t reserved_4395[0x439a - 0x4395];
    int8_t god_displayed_moods[5];
    uint8_t reserved_439f[0x43a4 - 0x439f];
    int8_t god_blessings[5];
    uint8_t reserved_43a9[0x43e0 - 0x43a9];
    int32_t god_months_since_festival[5];
    uint8_t reserved_43f4[0x4408 - 0x43f4];
    int32_t angriest_god; /* 1-based, 0 = none */
    uint8_t reserved_440c[0x4410 - 0x440c];
    int32_t no_immigration_cause;
    uint8_t reserved_4414[0x441c - 0x4414];
    int32_t health_demand;
    int32_t religion_demand;
    int32_t education_demand;
    int32_t entertainment_demand;
    int32_t peace_condition_6; /* peace explanation reason 6 */
    uint8_t reserved_4430[0x4434 - 0x4430];
    int32_t culture_explanation;
    int32_t prosperity_explanation;
    uint8_t reserved_443c[0x4440 - 0x443c];
    int32_t kingdom_explanation;
    int32_t peace_explanation;
    uint8_t reserved_4448[0x444c - 0x4448];
    int32_t initial_rank;
    int32_t personal_savings;
    uint32_t carried_income_previous_year;
    uint32_t carried_income_current_year;
    uint8_t reserved_445c[0x4460 - 0x445c];
    int16_t dock_building_ids[10];
    uint8_t reserved_4474[0x4478 - 0x4474];
    int16_t temple_complex_enabled;
    uint8_t reserved_447a[0x4488 - 0x447a];
    uint16_t native_value_4488;
    uint16_t temple_complex_upgrades;
    uint8_t reserved_448c[0x44a0 - 0x448c];
    int32_t city_score_base; /* subtracted from the city score */
    uint8_t reserved_44a4[0x44ac - 0x44a4];
    uint32_t native_value_44ac;
    uint32_t recruiter_placed;
    uint8_t reserved_44b4[0x44c8 - 0x44b4];
    int32_t festival_square_shows;
    uint8_t reserved_44cc[0x44e0 - 0x44cc];
    uint32_t provisional_tribute;
    uint32_t tribute_due;
    int32_t tribute_unpaid;
    int32_t tribute_unpaid_years;
    uint8_t reserved_44f0[0x4540 - 0x44f0];
    int32_t sentiment_low_mood_cause;
    uint8_t reserved_4544[0x4548 - 0x4544];
    int32_t kingdom_year_counter_c;
    int32_t kingdom_year_counter_d;
    int32_t kingdom_year_counter_e;
    int32_t kingdom_year_counter_f;
    uint8_t reserved_4558[0x4580 - 0x4558];
    int32_t salary_penalty;
    int32_t milestone_penalty;
    int32_t ignored_request_penalty;
    uint8_t reserved_458c[0x4590 - 0x458c];
    int32_t kingdom_change;
    uint8_t reserved_4594[0x45a8 - 0x4594];
    int32_t wage_rate_year_total; /* divided by 12 against the kingdom wage */
    uint8_t reserved_45ac[0x45cc - 0x45ac];
    int32_t effect_timer_45cc;
    uint8_t reserved_45d0[0x45e4 - 0x45d0];
    int32_t food_produced_this_month;
    uint8_t reserved_45e8[0x4630 - 0x45e8];
    uint32_t native_value_4630;
    int32_t enemy_presence_ticks;
    uint8_t reserved_4638[0x4644 - 0x4638];
    int32_t kingdom_soldiers_present;
    uint8_t reserved_4648[0x4658 - 0x4648];
    int32_t kingdom_year_counter_g;
    uint8_t reserved_465c[0x4664 - 0x465c];
    uint8_t transport_ships; /* walker kind 77 */
    uint8_t military_counts[PHARAOH_PLAYER_MILITARY_COUNTS]; /* indexed by PharaohPlayerMilitaryCount */
    uint8_t reserved_4670[0x4674 - 0x4670];
    int32_t access_anchor_building_id;
    uint8_t reserved_4678[0x4698 - 0x4678];
    int32_t kind13_formations;
    uint8_t reserved_469c[0x46a0 - 0x469c];
    uint32_t wages_forecast;
    uint8_t reserved_46a4[0x46a8 - 0x46a4];
    int32_t prosperity_cap;
    PharaohRoadNetworkRank largest_road_networks[PHARAOH_ROAD_NETWORK_RANKS];
    uint8_t reserved_46fc[0x4720 - 0x46fc];
    uint32_t tutorial_active_a;
    uint32_t tutorial_active_b;
    uint8_t reserved_4728[0x472c - 0x4728];
    int32_t temple_complex_building_id;
    int32_t monument_definition_ids[3];
    int32_t monument_building_ids[3];
    int32_t health_advice_fourth; /* health advisor alternate text, demand 4 */
    int32_t houses_missing_any_courthouse;
    int32_t plague_house_count;
    uint8_t reserved_4754[0x4758 - 0x4754];
    uint32_t special_expenses_current_year; /* requests and festivals */
    uint8_t reserved_475c[0x4768 - 0x475c];
    int32_t advice_advisor;
    uint8_t reserved_476c[0x47a0 - 0x476c];
    int32_t festival_square_x;
    int32_t festival_square_y;
    int32_t difficulty;
    uint32_t gold_income_previous_year;
    uint32_t gold_income_current_year;
    int32_t effect_timer_47b4;
    uint8_t reserved_47b8[0x4816 - 0x47b8];
    int8_t god_curses[5];
    uint8_t reserved_481b[0x4984 - 0x481b];
    int16_t ra_trade_bonus_months;
    int16_t ra_trade_penalty_months;
    int16_t ra_trade_minor_penalty_months;
    uint8_t reserved_498a[0x498c - 0x498a];
    int32_t force_request_resolution;
    uint32_t temple_god_bonus;
    uint8_t reserved_4994[0x4998 - 0x4994];
    int32_t osiris_flood_destroys_farms;
    uint8_t reserved_499c[0x49d4 - 0x499c];
    int16_t sphinx_stage_before_delete;
    uint8_t reserved_49d6[0x49d8 - 0x49d6];
} PharaohScenarioPlayerRuntime;

_Static_assert(
    offsetof(PharaohScenarioPlayerRuntime, player_active) == 0x2 &&
    offsetof(PharaohScenarioPlayerRuntime, native_value_0003) == 0x3 &&
    offsetof(PharaohScenarioPlayerRuntime, allocation_reserved_id) == 0x5 &&
    offsetof(PharaohScenarioPlayerRuntime, treasury) == 0xc &&
    offsetof(PharaohScenarioPlayerRuntime, health_rating) == 0x18 &&
    offsetof(PharaohScenarioPlayerRuntime, native_value_001c) == 0x1c &&
    offsetof(PharaohScenarioPlayerRuntime, population) == 0x24 &&
    offsetof(PharaohScenarioPlayerRuntime, school_age_population) == 0x2c &&
    offsetof(PharaohScenarioPlayerRuntime, academy_age_population) == 0x30 &&
    offsetof(PharaohScenarioPlayerRuntime, exit_x) == 0x2778 &&
    offsetof(PharaohScenarioPlayerRuntime, kingdom_exit_tile) == 0x2784 &&
    offsetof(PharaohScenarioPlayerRuntime, population_in_poor_housing) == 0x2708 &&
    offsetof(PharaohScenarioPlayerRuntime, population_in_fine_housing) == 0x270c &&
    offsetof(PharaohScenarioPlayerRuntime, resource_permissions) == 0x28b6 &&
    offsetof(PharaohScenarioPlayerRuntime, health_advisor_figure) == 0x2970 &&
    offsetof(PharaohScenarioPlayerRuntime, prosperity_supply_level) == 0x2974 &&
    offsetof(PharaohScenarioPlayerRuntime, food_known) == 0x298c &&
    offsetof(PharaohScenarioPlayerRuntime, resource_known) == 0x2995 &&
    offsetof(PharaohScenarioPlayerRuntime, labor_available) == 0x2b28 &&
    offsetof(PharaohScenarioPlayerRuntime, labor_categories) == 0x2b2c &&
    offsetof(PharaohScenarioPlayerRuntime, labor_employed) == 0x2bf4 &&
    offsetof(PharaohScenarioPlayerRuntime, labor_free_workers) == 0x2bf8 &&
    offsetof(PharaohScenarioPlayerRuntime, unemployment_rate) == 0x2bfc &&
    offsetof(PharaohScenarioPlayerRuntime, labor_unfilled) == 0x2c04 &&
    offsetof(PharaohScenarioPlayerRuntime, wage_rate) == 0x2c08 &&
    offsetof(PharaohScenarioPlayerRuntime, wage_rate_kingdom) == 0x2c0c &&
    offsetof(PharaohScenarioPlayerRuntime, wages_current_year) == 0x2c14 &&
    offsetof(PharaohScenarioPlayerRuntime, wages_expense_current_year) == 0x2c18 &&
    offsetof(PharaohScenarioPlayerRuntime, wages_previous_year) == 0x2c1c &&
    offsetof(PharaohScenarioPlayerRuntime, taxes_current_year) == 0x2c4c &&
    offsetof(PharaohScenarioPlayerRuntime, taxes_previous_year) == 0x2c50 &&
    offsetof(PharaohScenarioPlayerRuntime, trade_income_current_year) == 0x2c64 &&
    offsetof(PharaohScenarioPlayerRuntime, trade_income_previous_year) == 0x2c68 &&
    offsetof(PharaohScenarioPlayerRuntime, trade_expense_current_year) == 0x2c6c &&
    offsetof(PharaohScenarioPlayerRuntime, trade_expense_previous_year) == 0x2c70 &&
    offsetof(PharaohScenarioPlayerRuntime, interest_current_year) == 0x2c74 &&
    offsetof(PharaohScenarioPlayerRuntime, interest_previous_year) == 0x2c78 &&
    offsetof(PharaohScenarioPlayerRuntime, interest_expense_current_year) == 0x2c7c &&
    offsetof(PharaohScenarioPlayerRuntime, sundries_previous_year) == 0x2c80 &&
    offsetof(PharaohScenarioPlayerRuntime, sundries_current_year) == 0x2c84 &&
    offsetof(PharaohScenarioPlayerRuntime, construction_previous_year) == 0x2c88 &&
    offsetof(PharaohScenarioPlayerRuntime, construction_current_year) == 0x2c8c &&
    offsetof(PharaohScenarioPlayerRuntime, salary_previous_year) == 0x2c90 &&
    offsetof(PharaohScenarioPlayerRuntime, salary_expense_current_year) == 0x2c94 &&
    offsetof(PharaohScenarioPlayerRuntime, salary) == 0x2c98 &&
    offsetof(PharaohScenarioPlayerRuntime, rank_clamped) == 0x2c9c &&
    offsetof(PharaohScenarioPlayerRuntime, salary_current_year) == 0x2ca0 &&
    offsetof(PharaohScenarioPlayerRuntime, income_previous_year) == 0x2ca4 &&
    offsetof(PharaohScenarioPlayerRuntime, income_current_year) == 0x2ca8 &&
    offsetof(PharaohScenarioPlayerRuntime, expenses_previous_year) == 0x2cac &&
    offsetof(PharaohScenarioPlayerRuntime, expenses_current_year) == 0x2cb0 &&
    offsetof(PharaohScenarioPlayerRuntime, net_previous_year) == 0x2cb4 &&
    offsetof(PharaohScenarioPlayerRuntime, net_current_year) == 0x2cb8 &&
    offsetof(PharaohScenarioPlayerRuntime, treasury_copy) == 0x2cbc &&
    offsetof(PharaohScenarioPlayerRuntime, balance_current_year) == 0x2cc0 &&
    offsetof(PharaohScenarioPlayerRuntime, culture_rating) == 0x42cc &&
    offsetof(PharaohScenarioPlayerRuntime, prosperity_rating) == 0x42d0 &&
    offsetof(PharaohScenarioPlayerRuntime, monument_rating) == 0x42d4 &&
    offsetof(PharaohScenarioPlayerRuntime, kingdom_rating) == 0x42d8 &&
    offsetof(PharaohScenarioPlayerRuntime, peace_rating) == 0x42dc &&
    offsetof(PharaohScenarioPlayerRuntime, gold_delivered) == 0x42e0 &&
    offsetof(PharaohScenarioPlayerRuntime, prosperity_trend) == 0x42e4 &&
    offsetof(PharaohScenarioPlayerRuntime, kingdom_year_counter_a) == 0x42fc &&
    offsetof(PharaohScenarioPlayerRuntime, kingdom_year_counter_b) == 0x4300 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_more_entertainment) == 0x430c &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_more_education) == 0x4310 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_education) == 0x4314 &&
    offsetof(PharaohScenarioPlayerRuntime, education_advice_first) == 0x4318 &&
    offsetof(PharaohScenarioPlayerRuntime, education_advice_second) == 0x431c &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_dentist) == 0x4324 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_courthouse) == 0x4328 &&
    offsetof(PharaohScenarioPlayerRuntime, sphinx_stage) == 0x433a &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_health) == 0x433c &&
    offsetof(PharaohScenarioPlayerRuntime, health_advice_second) == 0x4344 &&
    offsetof(PharaohScenarioPlayerRuntime, health_advice_first) == 0x4348 &&
    offsetof(PharaohScenarioPlayerRuntime, health_advice_third) == 0x434c &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_religion) == 0x4350 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_second_religion) == 0x4354 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_third_religion) == 0x4358 &&
    offsetof(PharaohScenarioPlayerRuntime, religion_advice_flag) == 0x435c &&
    offsetof(PharaohScenarioPlayerRuntime, venue_shows) == 0x4360 &&
    offsetof(PharaohScenarioPlayerRuntime, entertainment_advice_mode) == 0x4380 &&
    offsetof(PharaohScenarioPlayerRuntime, entertainment_advice_flag) == 0x4384 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_entertainment) == 0x4388 &&
    offsetof(PharaohScenarioPlayerRuntime, god_moods) == 0x4390 &&
    offsetof(PharaohScenarioPlayerRuntime, god_displayed_moods) == 0x439a &&
    offsetof(PharaohScenarioPlayerRuntime, god_blessings) == 0x43a4 &&
    offsetof(PharaohScenarioPlayerRuntime, god_months_since_festival) == 0x43e0 &&
    offsetof(PharaohScenarioPlayerRuntime, angriest_god) == 0x4408 &&
    offsetof(PharaohScenarioPlayerRuntime, no_immigration_cause) == 0x4410 &&
    offsetof(PharaohScenarioPlayerRuntime, health_demand) == 0x441c &&
    offsetof(PharaohScenarioPlayerRuntime, religion_demand) == 0x4420 &&
    offsetof(PharaohScenarioPlayerRuntime, education_demand) == 0x4424 &&
    offsetof(PharaohScenarioPlayerRuntime, entertainment_demand) == 0x4428 &&
    offsetof(PharaohScenarioPlayerRuntime, peace_condition_6) == 0x442c &&
    offsetof(PharaohScenarioPlayerRuntime, culture_explanation) == 0x4434 &&
    offsetof(PharaohScenarioPlayerRuntime, prosperity_explanation) == 0x4438 &&
    offsetof(PharaohScenarioPlayerRuntime, kingdom_explanation) == 0x4440 &&
    offsetof(PharaohScenarioPlayerRuntime, peace_explanation) == 0x4444 &&
    offsetof(PharaohScenarioPlayerRuntime, initial_rank) == 0x444c &&
    offsetof(PharaohScenarioPlayerRuntime, personal_savings) == 0x4450 &&
    offsetof(PharaohScenarioPlayerRuntime, carried_income_previous_year) == 0x4454 &&
    offsetof(PharaohScenarioPlayerRuntime, carried_income_current_year) == 0x4458 &&
    offsetof(PharaohScenarioPlayerRuntime, dock_building_ids) == 0x4460 &&
    offsetof(PharaohScenarioPlayerRuntime, temple_complex_enabled) == 0x4478 &&
    offsetof(PharaohScenarioPlayerRuntime, native_value_4488) == 0x4488 &&
    offsetof(PharaohScenarioPlayerRuntime, temple_complex_upgrades) == 0x448a &&
    offsetof(PharaohScenarioPlayerRuntime, city_score_base) == 0x44a0 &&
    offsetof(PharaohScenarioPlayerRuntime, native_value_44ac) == 0x44ac &&
    offsetof(PharaohScenarioPlayerRuntime, recruiter_placed) == 0x44b0 &&
    offsetof(PharaohScenarioPlayerRuntime, festival_square_shows) == 0x44c8 &&
    offsetof(PharaohScenarioPlayerRuntime, provisional_tribute) == 0x44e0 &&
    offsetof(PharaohScenarioPlayerRuntime, tribute_due) == 0x44e4 &&
    offsetof(PharaohScenarioPlayerRuntime, tribute_unpaid) == 0x44e8 &&
    offsetof(PharaohScenarioPlayerRuntime, tribute_unpaid_years) == 0x44ec &&
    offsetof(PharaohScenarioPlayerRuntime, sentiment_low_mood_cause) == 0x4540 &&
    offsetof(PharaohScenarioPlayerRuntime, kingdom_year_counter_c) == 0x4548 &&
    offsetof(PharaohScenarioPlayerRuntime, kingdom_year_counter_d) == 0x454c &&
    offsetof(PharaohScenarioPlayerRuntime, kingdom_year_counter_e) == 0x4550 &&
    offsetof(PharaohScenarioPlayerRuntime, kingdom_year_counter_f) == 0x4554 &&
    offsetof(PharaohScenarioPlayerRuntime, salary_penalty) == 0x4580 &&
    offsetof(PharaohScenarioPlayerRuntime, milestone_penalty) == 0x4584 &&
    offsetof(PharaohScenarioPlayerRuntime, ignored_request_penalty) == 0x4588 &&
    offsetof(PharaohScenarioPlayerRuntime, kingdom_change) == 0x4590 &&
    offsetof(PharaohScenarioPlayerRuntime, wage_rate_year_total) == 0x45a8 &&
    offsetof(PharaohScenarioPlayerRuntime, effect_timer_45cc) == 0x45cc &&
    offsetof(PharaohScenarioPlayerRuntime, food_produced_this_month) == 0x45e4 &&
    offsetof(PharaohScenarioPlayerRuntime, native_value_4630) == 0x4630 &&
    offsetof(PharaohScenarioPlayerRuntime, enemy_presence_ticks) == 0x4634 &&
    offsetof(PharaohScenarioPlayerRuntime, kingdom_soldiers_present) == 0x4644 &&
    offsetof(PharaohScenarioPlayerRuntime, kingdom_year_counter_g) == 0x4658 &&
    offsetof(PharaohScenarioPlayerRuntime, transport_ships) == 0x4664 &&
    offsetof(PharaohScenarioPlayerRuntime, military_counts) == 0x4665 &&
    offsetof(PharaohScenarioPlayerRuntime, access_anchor_building_id) == 0x4674 &&
    offsetof(PharaohScenarioPlayerRuntime, kind13_formations) == 0x4698 &&
    offsetof(PharaohScenarioPlayerRuntime, wages_forecast) == 0x46a0 &&
    offsetof(PharaohScenarioPlayerRuntime, prosperity_cap) == 0x46a8 &&
    offsetof(PharaohScenarioPlayerRuntime, largest_road_networks) == 0x46ac &&
    offsetof(PharaohScenarioPlayerRuntime, tutorial_active_a) == 0x4720 &&
    offsetof(PharaohScenarioPlayerRuntime, tutorial_active_b) == 0x4724 &&
    offsetof(PharaohScenarioPlayerRuntime, temple_complex_building_id) == 0x472c &&
    offsetof(PharaohScenarioPlayerRuntime, monument_definition_ids) == 0x4730 &&
    offsetof(PharaohScenarioPlayerRuntime, monument_building_ids) == 0x473c &&
    offsetof(PharaohScenarioPlayerRuntime, health_advice_fourth) == 0x4748 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_any_courthouse) == 0x474c &&
    offsetof(PharaohScenarioPlayerRuntime, plague_house_count) == 0x4750 &&
    offsetof(PharaohScenarioPlayerRuntime, special_expenses_current_year) == 0x4758 &&
    offsetof(PharaohScenarioPlayerRuntime, advice_advisor) == 0x4768 &&
    offsetof(PharaohScenarioPlayerRuntime, festival_square_x) == 0x47a0 &&
    offsetof(PharaohScenarioPlayerRuntime, festival_square_y) == 0x47a4 &&
    offsetof(PharaohScenarioPlayerRuntime, difficulty) == 0x47a8 &&
    offsetof(PharaohScenarioPlayerRuntime, gold_income_previous_year) == 0x47ac &&
    offsetof(PharaohScenarioPlayerRuntime, gold_income_current_year) == 0x47b0 &&
    offsetof(PharaohScenarioPlayerRuntime, effect_timer_47b4) == 0x47b4 &&
    offsetof(PharaohScenarioPlayerRuntime, god_curses) == 0x4816 &&
    offsetof(PharaohScenarioPlayerRuntime, ra_trade_bonus_months) == 0x4984 &&
    offsetof(PharaohScenarioPlayerRuntime, ra_trade_penalty_months) == 0x4986 &&
    offsetof(PharaohScenarioPlayerRuntime, ra_trade_minor_penalty_months) == 0x4988 &&
    offsetof(PharaohScenarioPlayerRuntime, force_request_resolution) == 0x498c &&
    offsetof(PharaohScenarioPlayerRuntime, temple_god_bonus) == 0x4990 &&
    offsetof(PharaohScenarioPlayerRuntime, osiris_flood_destroys_farms) == 0x4998 &&
    offsetof(PharaohScenarioPlayerRuntime, sphinx_stage_before_delete) == 0x49d4 &&
    sizeof(PharaohScenarioPlayerRuntime) == 0x49d8, "native player record layout");

#endif
