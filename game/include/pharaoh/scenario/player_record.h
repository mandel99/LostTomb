#ifndef PHARAOH_SCENARIO_PLAYER_RECORD_H
#define PHARAOH_SCENARIO_PLAYER_RECORD_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/city/labor_types.h"
#include "pharaoh/map/road_network_types.h"
#include "pharaoh/population/age_counts.h"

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
        struct { uint8_t allocation_native_04,allocation_reserved_id,allocation_native_06[2]; int32_t tax_rate; };
    };
    int32_t treasury;
    union { uint8_t reserved_0010[0x0c];
        struct { uint8_t health_native_10[4]; int32_t rating_0014; /* 50 for a new player */
            int32_t health_rating; };
        int32_t happiness; /* the -debug " Happiness" line of 0x0051F790 */
    };
    uint32_t native_value_001c;
    int32_t native_value_0020; /* 3 for a new player */
    int32_t population;
    uint8_t reserved_0028[4];
    int32_t school_age_population;
    int32_t academy_age_population;
    uint8_t reserved_0034[0x0038 - 0x0034];
    int32_t room_in_houses; /* positive when immigrants can move in */
    PharaohPopulationHistory population_history;
    int16_t people_at_age[100];
    uint32_t tier_population[20];
    uint8_t reserved_26dc[0x26f8 - 0x26dc];
    int32_t displaced_population; /* lost their homes, not yet back in the census (004E91E0/004E9250) */
    uint8_t reserved_26fc[0x2708 - 0x26fc];
    int32_t population_in_poor_housing; /* a share above 95% lowers prosperity */
    int32_t population_in_fine_housing; /* a share above 10% raises prosperity */
    uint8_t reserved_2710[0x2728 - 0x2710];
    int32_t refused_immigrants_today;
    int32_t migration_percentage;
    uint8_t reserved_2730[0x273c - 0x2730];
    int32_t migration_newcomers;
    int32_t migration_state;
    uint8_t reserved_2744[0x2752 - 0x2744];
    int16_t storage_city_cursor;
    uint8_t reserved_2754[0x2778 - 0x2754];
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
    uint8_t reserved_2788[0x2790 - 0x2788];
    int32_t walker_generation_base_building_id; /* its worker percentage paces the 0x54-0x57 and 0xbb-0xbd spawns */
    int16_t flood_city_countdown;
    /* Older saves keep the per-resource WORD counts here; 004D18B0 widens
       them into resources_withdrawn and resources_stored. */
    int16_t legacy_resources_withdrawn[36];
    int16_t legacy_resources_stored[36];
    int16_t trade_status[36];          /* per resource trade state set by the trade advisor */
    int16_t trade_amount_hundreds[36]; /* per resource, in hundreds */
    int16_t resource_permissions[36]; /* nonzero: the industry is switched off */
    uint8_t reserved_28fe[0x2900 - 0x28fe];
    /* Older save layouts kept these here; the upgrade steps 004D1880 and
       004D1A70 move them to granary_food_totals and the workshop tables. */
    uint32_t legacy_granary_food_totals[7];
    int16_t legacy_workshop_stock[20];
    int16_t legacy_workshop_space[20];
    uint32_t food_stored_total;
    uint32_t food_types_available;
    int32_t prosperity_supply_level; /* 0 or 1 lowers prosperity */
    uint8_t reserved_2978[0x297c - 0x2978];
    int32_t burial_goods_resource;  /* resource of the open burial provisions dialog */
    int32_t burial_goods_delivered; /* delivered when the dialog opened */
    int32_t burial_goods_amount;    /* amount chosen to send */
    uint8_t reserved_2988[0x298c - 0x2988];
    uint8_t food_known[9];
    uint8_t resource_known[36];
    uint8_t reserved_29b9[0x2a88 - 0x29b9];
    int32_t resource_stockpiled[36];
    uint32_t food_months;
    uint32_t staffed_granaries;
    uint8_t reserved_2b20[0x2b28 - 0x2b20];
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
    uint32_t tax_population_collected[2];
    uint32_t tax_population_uncollected[2];
    uint32_t tax_coverage[3];
    uint32_t taxes_collected[2]; /* plebs, nobles */
    uint32_t taxes_uncollected[2]; /* plebs, nobles */
    uint32_t taxes_current_year;
    uint32_t taxes_previous_year;
    uint32_t tax_weighted[2][2]; /* PharaohTaxWeightedBand rows: collected, uncollected */
    uint32_t trade_income_current_year;
    uint32_t trade_income_previous_year;
    uint32_t trade_expense_current_year;
    uint32_t trade_expense_previous_year;
    uint32_t interest_current_year;
    uint32_t interest_previous_year;
    uint32_t interest_expense_current_year; /* finance expense copy */
    uint32_t sundries_previous_year;
    union { uint32_t sundries_current_year; int32_t stolen_amount_total; /* thefts add here */ };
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
    uint8_t reserved_2cc4[0x3c64 - 0x2cc4];
    int32_t workshop_stock[40]; /* raw material held by the workshops, per industry type */
    int32_t workshop_space[40]; /* raw-material demand per industry type */
    uint8_t reserved_3da4[0x42a4 - 0x3da4];
    /* cleared with the house demands (00454D70); nothing counts them */
    int32_t unused_demand_counters[4][2];
    int32_t caravan_import_resource; /* trader yard import cursor, 1..0x23 */
    int32_t caravan_backup_import_resource;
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
    int32_t houses_missing_water;
    int32_t houses_missing_well;
    int32_t houses_missing_more_entertainment;
    int32_t houses_missing_more_education;
    int32_t houses_missing_education;
    int32_t houses_requiring_school;
    int32_t houses_requiring_library;
    int32_t unused_house_demand; /* cleared with the demands; never counted */
    int32_t houses_missing_dentist;
    int32_t houses_missing_courthouse;
    int32_t houses_missing_food;
    uint8_t reserved_4330[0x433a - 0x4330];
    int16_t sphinx_stage;
    int32_t houses_missing_health;
    int32_t houses_missing_more_health;
    int32_t houses_requiring_dentist; /* health advisor alternate text, demand 2 */
    int32_t houses_requiring_courthouse; /* health advisor alternate text, demand 1 */
    int32_t houses_requiring_health; /* health advisor alternate text, demand 3 */
    int32_t houses_missing_religion;
    int32_t houses_missing_second_religion;
    int32_t houses_missing_third_religion;
    int32_t houses_requiring_religion;
    int32_t venue_shows[4][2]; /* booth, bandstand, pavilion, senet house: [0] shows */
    int32_t entertainment_advice_mode;
    union { int32_t entertainment_advice_flag;
        int32_t average_entertainment; /* house average from the culture pass */ };
    int32_t houses_missing_entertainment;
    int32_t months_since_festival; /* festival dialog wait text */
    int8_t god_moods[5];
    uint8_t reserved_4395[0x439a - 0x4395];
    int8_t god_displayed_moods[5];
    uint8_t reserved_439f[0x43a4 - 0x439f];
    int8_t god_wrath_bolts[5]; /* 004E9890 adds the wrath table while mood < 50 */
    uint8_t reserved_43a9[0x43c2 - 0x43a9];
    int8_t god_state_43c2[5]; /* cleared per god by the gods init */
    uint8_t reserved_43c7[0x43cc - 0x43c7];
    int8_t god_state_43cc[5]; /* cleared per god by the gods init */
    uint8_t reserved_43d1[0x43d6 - 0x43d1];
    int8_t god_state_43d6[5]; /* cleared per god by the gods init */
    uint8_t reserved_43db[0x43e0 - 0x43db];
    int32_t god_months_since_festival[5];
    uint8_t reserved_43f4[0x4408 - 0x43f4];
    int32_t angriest_god; /* 1-based, 0 = none */
    uint8_t reserved_440c[0x4410 - 0x440c];
    int32_t no_immigration_cause;
    uint8_t reserved_4414[0x4418 - 0x4414];
    uint32_t walker_contact_counter;
    int32_t health_demand;
    int32_t religion_demand;
    int32_t education_demand;
    int32_t entertainment_demand;
    int32_t rioters; /* peace explanation reason 6 */
    int32_t selected_rating; /* ratings advisor button */
    int32_t culture_explanation;
    int32_t prosperity_explanation;
    int32_t monument_rating_reset; /* cleared after each rating update */
    int32_t kingdom_explanation;
    int32_t peace_explanation;
    uint8_t reserved_4448[0x444c - 0x4448];
    int32_t initial_rank;
    int32_t personal_savings;
    uint32_t carried_income_previous_year;
    uint32_t carried_income_current_year;
    int32_t donation_amount; /* donate dialog amount */
    int16_t dock_building_ids[10];
    uint8_t reserved_4474[0x4478 - 0x4474];
    int16_t temple_complex_enabled;
    int16_t animal_count; /* herd animals and birds alive */
    int16_t sea_trade_cities; /* open sea trade cities counted this month */
    int16_t land_trade_cities; /* open land trade cities counted this month */
    int16_t sea_trader_cooldown;
    int16_t land_trader_cooldown;
    uint8_t reserved_4484[0x4488 - 0x4484];
    uint16_t native_value_4488;
    uint16_t temple_complex_upgrades;
    union { uint16_t festival_cost_current_year; int16_t robbery_count; /* counted by thefts */ };
    uint16_t festival_cost_previous_year;
    int32_t trade_import_resource; /* import yard search cursor, 1..0x23 */
    int32_t trade_export_resource; /* export yard search cursor, 1..0x23 */
    int32_t bailout_received;   /* the one debt bailout was paid */
    int32_t debt_warning_shown; /* cleared while the treasury is positive */
    int32_t city_score_base; /* subtracted from the city score */
    uint8_t reserved_44a4[0x44ac - 0x44a4];
    uint32_t monument_site_building_id; /* building of type 0x5F */
    uint32_t recruiter_placed;
    uint8_t reserved_44b4[0x44c8 - 0x44b4];
    int32_t festival_square_shows;
    int32_t festival_square_no_shows; /* zoo venues without a show, by weight */
    int32_t countdown_active; /* decremented by 0x004EA740 */
    int32_t countdown_value;
    int32_t countdown_extension_months; /* months granted by the last continue */
    uint32_t wage_units_current_year;
    uint32_t provisional_tribute;
    uint32_t tribute_due;
    int32_t tribute_unpaid;
    int32_t tribute_unpaid_years;
    int32_t festival_god_choice;   /* festival dialog selection */
    int32_t festival_size_choice;  /* festival dialog selection 1..3 */
    int32_t festival_size;         /* planned festival, 0 = none */
    int32_t festival_months_left;
    int32_t festival_god;
    union {
        struct { int32_t festival_small_cost, festival_large_cost, festival_grand_cost; };
        int32_t festival_costs[3]; /* by festival size */
    };
    int32_t festival_grand_beer;
    int32_t festival_grand_unavailable;
    int32_t average_religion, average_education, average_health; /* house averages */
    uint8_t reserved_4524[4];
    int32_t festival_wait_a;
    int32_t festival_wait_b;
    uint8_t reserved_4530[4];
    int32_t sentiment_unemployment; /* unemployment the last sentiment pass saw */
    int32_t previous_happiness;     /* happiness the warnings compare against */
    uint8_t reserved_453c[4];
    int32_t sentiment_low_mood_cause;
    int32_t law_breach;
    int32_t kingdom_year_counter_c;
    int32_t kingdom_year_counter_d;
    int32_t kingdom_year_counter_e;
    int32_t kingdom_year_counter_f;
    int32_t gift_choice;        /* gift dialog size 0..2 */
    int32_t gift_sent;
    int32_t gift_count;         /* gifts sent this year */
    uint8_t reserved_4564[0x4568 - 0x4564];
    int32_t gift_name_index[3]; /* by gift size */
    int32_t gift_cost[3];       /* by gift size */
    int32_t salary_penalty;
    int32_t milestone_penalty;
    int32_t ignored_request_penalty;
    int32_t kingdom_rating_last; /* kingdom rating at the previous monthly update */
    int32_t kingdom_change;
    int32_t natives_restless;   /* read by the tower sentry (004971CF) and the debug panel */
    uint8_t reserved_4598[4];
    int32_t walker_generation_spawn_gate; /* set by the 0x50 building's spawn; the 0x3a walker needs it positive */
    int32_t meeting_point_x;
    int32_t meeting_point_y;
    int32_t wage_units_previous_year; /* divided by 12 against the kingdom wage */
    int32_t food_monthly_need;
    uint32_t houses_food_under_100;
    uint32_t houses_food_under_50;
    uint32_t houses_food_under_50_with_food;
    uint8_t reserved_45bc[0x45cc - 0x45bc];
    int32_t effect_timer_45cc;
    int32_t enemies_to_leave;
    uint8_t reserved_45d4[0x45d8 - 0x45d4];
    int32_t god_low_mood_delay; /* months; set to 20 while a shown mood is below 30 */
    int32_t food_consumed_last_month;
    int32_t food_produced_last_month;
    int32_t food_produced_this_month;
    uint8_t reserved_45e8[0x45ec - 0x45e8];
    uint32_t tax_forecast;
    uint8_t reserved_45f0[0x4630 - 0x45f0];
    uint32_t native_value_4630;
    int32_t enemy_presence_ticks;
    int32_t sentiment_wage_rate; /* wage rate the last sentiment pass saw */
    int32_t population_in_huts;       /* house levels 0-1 (00458F80) */
    int32_t population_in_residences; /* house levels 10 and above */
    int32_t kingdom_soldiers_present;
    uint8_t reserved_4648[0x4658 - 0x4648];
    union { int32_t kingdom_year_counter_g; int32_t collapse_count; /* collapses, capped at 12 */ };
    uint8_t reserved_465c[0x4664 - 0x465c];
    uint8_t transport_ships; /* walker kind 77 */
    uint8_t military_counts[PHARAOH_PLAYER_MILITARY_COUNTS]; /* indexed by PharaohPlayerMilitaryCount */
    uint8_t reserved_4670[0x4674 - 0x4670];
    int32_t access_anchor_building_id;
    int32_t soldiers; /* military summary row */
    uint8_t reserved_467c[0x468b - 0x467c];
    uint8_t sentiment_housing_due; /* housing mood runs every other pass */
    uint8_t reserved_468c[0x4698 - 0x468c];
    int32_t kind13_formations;
    int32_t highest_population; /* the largest census total so far */
    uint32_t wages_forecast;
    int32_t luxury_kinds_available; /* recounted by the trader spawn update */
    int32_t prosperity_cap;
    PharaohRoadNetworkRank largest_road_networks[PHARAOH_ROAD_NETWORK_RANKS];
    int32_t houses_missing_second_luxury; /* house check 00453B40 */
    /* Consumed by a departing river boat without cargo (00494BF9); no native
       code sets it outside the saved game. */
    uint32_t river_boat_pending_cargo;
    /* Cleared by every walker update cycle (00489B70); no native code
       reads it outside the save relayout. */
    int32_t unused_walker_cycle_count;
    uint8_t reserved_4708[0x4714 - 0x4708];
    int32_t mission_lost_message_shown; /* 004EA2C0 posts the defeat message once */
    int32_t mission_won_window_shown;   /* 004EA2C0 opens the victory window once */
    uint32_t city_state_word; /* cleared when a campaign city is continued */
    uint32_t tutorial_active_a;
    uint32_t tutorial_active_b;
    int32_t attacking_natives;
    int32_t temple_complex_building_id;
    int32_t monument_definition_ids[3];
    int32_t monument_building_ids[3];
    int32_t houses_requiring_more_courthouse; /* health advisor alternate text, demand 4 */
    int32_t houses_missing_any_courthouse;
    int32_t plague_house_count;
    uint32_t special_expenses_previous_year;
    uint32_t special_expenses_current_year; /* requests and festivals */
    int32_t migration_newcomers_previous; /* newcomers of the last 16-day period */
    int32_t crime_level; /* crime summary row grade */
    union { int32_t criminals;   /* shown with a high crime level */
        int32_t stolen_amount_current_year; /* thefts add here */ };
    int32_t advice_advisor;
    uint32_t imports_current_year;
    uint32_t imports_previous_year;
    uint32_t imports_accumulator;
    uint32_t exports_current_year;
    uint32_t exports_previous_year;
    uint32_t exports_accumulator;
    union { uint32_t festival_events_current_year; int32_t savings_lost; /* savings lost to collapses */ };
    uint8_t reserved_4788[0x479c - 0x4788];
    uint32_t menu_table_value_479c; /* first cell of the difficulty table view */
    int32_t festival_square_x;
    int32_t festival_square_y;
    int32_t difficulty;
    uint32_t gold_income_previous_year;
    uint32_t gold_income_current_year;
    int32_t effect_timer_47b4;
    uint8_t reserved_47b8[0x4814 - 0x47b8];
    int16_t festival_square_placed;
    int8_t god_happy_ankhs[5]; /* 004E9890 adds the happy table while mood > 50 */
    uint8_t reserved_481b[0x4820 - 0x481b];
    /* No runtime writer: the only stores are the save relayout 004D1AD0,
       which copies the old +0x481C (0x004D2E86 -> 0x004D2E9A) and the old
       +0x4824 (0x004D2EA1 -> 0x004D2EB4) here. Read by 0052B6D0 (0x0052BBCB,
       0x0052C2E4 and 0x0052BBD5, 0x0052C2EC) and 0053C100 (0x0053CC73). */
    int32_t reserved_wait_flag;   /* zero lets 0052B6D0 show the completed wait */
    uint8_t reserved_4824[0x4828 - 0x4824];
    int32_t reserved_wait_months; /* 0052B6D0 compares it with 12 */
    int32_t debt_months, debt_years; /* months and whole years in debt */
    int32_t resource_scroll; /* first visible row of the resource list */
    int32_t resource_settings_seen; /* set when the resource settings window draws (0055AD30) */
    uint32_t granary_food_totals[9];
    uint32_t resources_withdrawn[36];
    uint32_t resources_stored[36];
    uint8_t reserved_4980[0x4984 - 0x4980];
    int16_t ra_trade_bonus_months;
    int16_t ra_trade_penalty_months;
    int16_t ra_trade_minor_penalty_months;
    uint8_t reserved_498a[0x498c - 0x498a];
    int32_t force_request_resolution;
    uint32_t temple_god_bonus;
    int32_t osiris_double_farm_yield;
    int32_t osiris_flood_destroys_farms;
    uint32_t salary_enabled;
    int32_t boats_out; /* walker types 0x5D and 0x64 alive: combat init adds, delete removes */
    /* The gift button (0044EE8A) sets the accepted gift's item entry; nothing
       reads it. */
    uint8_t gift_received[0x49cc - 0x49a4];
    uint8_t resource_list_filter; /* resource advisor filter, cleared when an advisor opens */
    uint8_t reserved_49cd[0x49d4 - 0x49cd];
    int16_t sphinx_stage_before_delete;
    uint8_t reserved_49d6[0x49d8 - 0x49d6];
} PharaohScenarioPlayerRuntime;

_Static_assert(
    offsetof(PharaohScenarioPlayerRuntime, player_active) == 0x2 &&
    offsetof(PharaohScenarioPlayerRuntime, native_value_0003) == 0x3 &&
    offsetof(PharaohScenarioPlayerRuntime, allocation_reserved_id) == 0x5 &&
    offsetof(PharaohScenarioPlayerRuntime, tax_rate) == 0x8 &&
    offsetof(PharaohScenarioPlayerRuntime, treasury) == 0xc &&
    offsetof(PharaohScenarioPlayerRuntime, health_rating) == 0x18 &&
    offsetof(PharaohScenarioPlayerRuntime, native_value_001c) == 0x1c &&
    offsetof(PharaohScenarioPlayerRuntime, population) == 0x24 &&
    offsetof(PharaohScenarioPlayerRuntime, school_age_population) == 0x2c &&
    offsetof(PharaohScenarioPlayerRuntime, academy_age_population) == 0x30 &&
    offsetof(PharaohScenarioPlayerRuntime, exit_x) == 0x2778 &&
    offsetof(PharaohScenarioPlayerRuntime, kingdom_exit_tile) == 0x2784 &&
    offsetof(PharaohScenarioPlayerRuntime, people_at_age) == 0x25c4 &&
    offsetof(PharaohScenarioPlayerRuntime, population_history) == 0x3c &&
    offsetof(PharaohScenarioPlayerRuntime, people_at_age) == 0x25c4 &&
    offsetof(PharaohScenarioPlayerRuntime, tier_population) == 0x268c &&
    offsetof(PharaohScenarioPlayerRuntime, population_history) == 0x3c &&
    offsetof(PharaohScenarioPlayerRuntime, people_at_age) == 0x25c4 &&
    offsetof(PharaohScenarioPlayerRuntime, tier_population) == 0x268c &&
    offsetof(PharaohScenarioPlayerRuntime, displaced_population) == 0x26f8 &&
    offsetof(PharaohScenarioPlayerRuntime, population_in_poor_housing) == 0x2708 &&
    offsetof(PharaohScenarioPlayerRuntime, population_in_huts) == 0x463c &&
    offsetof(PharaohScenarioPlayerRuntime, highest_population) == 0x469c &&
    offsetof(PharaohScenarioPlayerRuntime, population_in_fine_housing) == 0x270c &&
    offsetof(PharaohScenarioPlayerRuntime, storage_city_cursor) == 0x2752 &&
    offsetof(PharaohScenarioPlayerRuntime, flood_city_countdown) == 0x2794 &&
    offsetof(PharaohScenarioPlayerRuntime, resource_permissions) == 0x28b6 &&
    offsetof(PharaohScenarioPlayerRuntime, food_stored_total) == 0x296c &&
    offsetof(PharaohScenarioPlayerRuntime, food_types_available) == 0x2970 &&
    offsetof(PharaohScenarioPlayerRuntime, prosperity_supply_level) == 0x2974 &&
    offsetof(PharaohScenarioPlayerRuntime, food_known) == 0x298c &&
    offsetof(PharaohScenarioPlayerRuntime, resource_known) == 0x2995 &&
    offsetof(PharaohScenarioPlayerRuntime, food_months) == 0x2b18 &&
    offsetof(PharaohScenarioPlayerRuntime, staffed_granaries) == 0x2b1c &&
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
    offsetof(PharaohScenarioPlayerRuntime, tax_population_collected) == 0x2c20 &&
    offsetof(PharaohScenarioPlayerRuntime, tax_population_uncollected) == 0x2c28 &&
    offsetof(PharaohScenarioPlayerRuntime, tax_coverage) == 0x2c30 &&
    offsetof(PharaohScenarioPlayerRuntime, taxes_collected) == 0x2c3c &&
    offsetof(PharaohScenarioPlayerRuntime, taxes_uncollected) == 0x2c44 &&
    offsetof(PharaohScenarioPlayerRuntime, taxes_current_year) == 0x2c4c &&
    offsetof(PharaohScenarioPlayerRuntime, taxes_previous_year) == 0x2c50 &&
    offsetof(PharaohScenarioPlayerRuntime, tax_weighted) == 0x2c54 &&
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
    offsetof(PharaohScenarioPlayerRuntime, houses_requiring_school) == 0x4318 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_requiring_library) == 0x431c &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_dentist) == 0x4324 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_courthouse) == 0x4328 &&
    offsetof(PharaohScenarioPlayerRuntime, sphinx_stage) == 0x433a &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_health) == 0x433c &&
    offsetof(PharaohScenarioPlayerRuntime, houses_requiring_dentist) == 0x4344 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_requiring_courthouse) == 0x4348 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_requiring_health) == 0x434c &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_religion) == 0x4350 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_second_religion) == 0x4354 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_third_religion) == 0x4358 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_requiring_religion) == 0x435c &&
    offsetof(PharaohScenarioPlayerRuntime, venue_shows) == 0x4360 &&
    offsetof(PharaohScenarioPlayerRuntime, entertainment_advice_mode) == 0x4380 &&
    offsetof(PharaohScenarioPlayerRuntime, entertainment_advice_flag) == 0x4384 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_entertainment) == 0x4388 &&
    offsetof(PharaohScenarioPlayerRuntime, god_moods) == 0x4390 &&
    offsetof(PharaohScenarioPlayerRuntime, god_displayed_moods) == 0x439a &&
    offsetof(PharaohScenarioPlayerRuntime, god_wrath_bolts) == 0x43a4 &&
    offsetof(PharaohScenarioPlayerRuntime, god_months_since_festival) == 0x43e0 &&
    offsetof(PharaohScenarioPlayerRuntime, angriest_god) == 0x4408 &&
    offsetof(PharaohScenarioPlayerRuntime, no_immigration_cause) == 0x4410 &&
    offsetof(PharaohScenarioPlayerRuntime, walker_contact_counter) == 0x4418 &&
    offsetof(PharaohScenarioPlayerRuntime, health_demand) == 0x441c &&
    offsetof(PharaohScenarioPlayerRuntime, religion_demand) == 0x4420 &&
    offsetof(PharaohScenarioPlayerRuntime, education_demand) == 0x4424 &&
    offsetof(PharaohScenarioPlayerRuntime, entertainment_demand) == 0x4428 &&
    offsetof(PharaohScenarioPlayerRuntime, rioters) == 0x442c &&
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
    offsetof(PharaohScenarioPlayerRuntime, festival_cost_current_year) == 0x448c &&
    offsetof(PharaohScenarioPlayerRuntime, festival_cost_previous_year) == 0x448e &&
    offsetof(PharaohScenarioPlayerRuntime, city_score_base) == 0x44a0 &&
    offsetof(PharaohScenarioPlayerRuntime, legacy_granary_food_totals) == 0x2900 &&
    offsetof(PharaohScenarioPlayerRuntime, legacy_workshop_stock) == 0x291c &&
    offsetof(PharaohScenarioPlayerRuntime, legacy_workshop_space) == 0x2944 &&
    offsetof(PharaohScenarioPlayerRuntime, workshop_stock) == 0x3c64 &&
    offsetof(PharaohScenarioPlayerRuntime, workshop_space) == 0x3d04 &&
    offsetof(PharaohScenarioPlayerRuntime, unused_demand_counters) == 0x42a4 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_water) == 0x4304 &&
    offsetof(PharaohScenarioPlayerRuntime, unused_house_demand) == 0x4320 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_food) == 0x432c &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_more_health) == 0x4340 &&
    offsetof(PharaohScenarioPlayerRuntime, trade_import_resource) == 0x4490 &&
    offsetof(PharaohScenarioPlayerRuntime, trade_export_resource) == 0x4494 &&
    offsetof(PharaohScenarioPlayerRuntime, caravan_import_resource) == 0x42c4 &&
    offsetof(PharaohScenarioPlayerRuntime, animal_count) == 0x447a &&
    offsetof(PharaohScenarioPlayerRuntime, sea_trade_cities) == 0x447c &&
    offsetof(PharaohScenarioPlayerRuntime, land_trade_cities) == 0x447e &&
    offsetof(PharaohScenarioPlayerRuntime, sea_trader_cooldown) == 0x4480 &&
    offsetof(PharaohScenarioPlayerRuntime, land_trader_cooldown) == 0x4482 &&
    offsetof(PharaohScenarioPlayerRuntime, luxury_kinds_available) == 0x46a4 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_second_luxury) == 0x46fc &&
    offsetof(PharaohScenarioPlayerRuntime, unused_walker_cycle_count) == 0x4704 &&
    offsetof(PharaohScenarioPlayerRuntime, natives_restless) == 0x4594 &&
    offsetof(PharaohScenarioPlayerRuntime, river_boat_pending_cargo) == 0x4700 &&
    offsetof(PharaohScenarioPlayerRuntime, mission_lost_message_shown) == 0x4714 &&
    offsetof(PharaohScenarioPlayerRuntime, mission_won_window_shown) == 0x4718 &&
    offsetof(PharaohScenarioPlayerRuntime, gift_received) == 0x49a4 &&
    offsetof(PharaohScenarioPlayerRuntime, countdown_extension_months) == 0x44d8 &&
    offsetof(PharaohScenarioPlayerRuntime, burial_goods_resource) == 0x297c &&
    offsetof(PharaohScenarioPlayerRuntime, burial_goods_delivered) == 0x2980 &&
    offsetof(PharaohScenarioPlayerRuntime, burial_goods_amount) == 0x2984 &&
    offsetof(PharaohScenarioPlayerRuntime, god_state_43c2) == 0x43c2 &&
    offsetof(PharaohScenarioPlayerRuntime, god_state_43cc) == 0x43cc &&
    offsetof(PharaohScenarioPlayerRuntime, god_state_43d6) == 0x43d6 &&
    offsetof(PharaohScenarioPlayerRuntime, god_low_mood_delay) == 0x45d8 &&
    offsetof(PharaohScenarioPlayerRuntime, caravan_backup_import_resource) == 0x42c8 &&
    offsetof(PharaohScenarioPlayerRuntime, rating_0014) == 0x14 &&
    offsetof(PharaohScenarioPlayerRuntime, native_value_0020) == 0x20 &&
    offsetof(PharaohScenarioPlayerRuntime, monument_site_building_id) == 0x44ac &&
    offsetof(PharaohScenarioPlayerRuntime, recruiter_placed) == 0x44b0 &&
    offsetof(PharaohScenarioPlayerRuntime, festival_square_shows) == 0x44c8 &&
    offsetof(PharaohScenarioPlayerRuntime, countdown_active) == 0x44d0 &&
    offsetof(PharaohScenarioPlayerRuntime, countdown_value) == 0x44d4 &&
    offsetof(PharaohScenarioPlayerRuntime, wage_units_current_year) == 0x44dc &&
    offsetof(PharaohScenarioPlayerRuntime, provisional_tribute) == 0x44e0 &&
    offsetof(PharaohScenarioPlayerRuntime, tribute_due) == 0x44e4 &&
    offsetof(PharaohScenarioPlayerRuntime, tribute_unpaid) == 0x44e8 &&
    offsetof(PharaohScenarioPlayerRuntime, tribute_unpaid_years) == 0x44ec &&
    offsetof(PharaohScenarioPlayerRuntime, sentiment_low_mood_cause) == 0x4540 &&
    offsetof(PharaohScenarioPlayerRuntime, law_breach) == 0x4544 &&
    offsetof(PharaohScenarioPlayerRuntime, kingdom_year_counter_c) == 0x4548 &&
    offsetof(PharaohScenarioPlayerRuntime, kingdom_year_counter_d) == 0x454c &&
    offsetof(PharaohScenarioPlayerRuntime, kingdom_year_counter_e) == 0x4550 &&
    offsetof(PharaohScenarioPlayerRuntime, kingdom_year_counter_f) == 0x4554 &&
    offsetof(PharaohScenarioPlayerRuntime, salary_penalty) == 0x4580 &&
    offsetof(PharaohScenarioPlayerRuntime, milestone_penalty) == 0x4584 &&
    offsetof(PharaohScenarioPlayerRuntime, ignored_request_penalty) == 0x4588 &&
    offsetof(PharaohScenarioPlayerRuntime, kingdom_change) == 0x4590 &&
    offsetof(PharaohScenarioPlayerRuntime, meeting_point_x) == 0x45a0 &&
    offsetof(PharaohScenarioPlayerRuntime, meeting_point_y) == 0x45a4 &&
    offsetof(PharaohScenarioPlayerRuntime, wage_units_previous_year) == 0x45a8 &&
    offsetof(PharaohScenarioPlayerRuntime, food_monthly_need) == 0x45ac &&
    offsetof(PharaohScenarioPlayerRuntime, houses_food_under_100) == 0x45b0 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_food_under_50) == 0x45b4 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_food_under_50_with_food) == 0x45b8 &&
    offsetof(PharaohScenarioPlayerRuntime, effect_timer_45cc) == 0x45cc &&
    offsetof(PharaohScenarioPlayerRuntime, enemies_to_leave) == 0x45d0 &&
    offsetof(PharaohScenarioPlayerRuntime, food_produced_this_month) == 0x45e4 &&
    offsetof(PharaohScenarioPlayerRuntime, tax_forecast) == 0x45ec &&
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
    offsetof(PharaohScenarioPlayerRuntime, attacking_natives) == 0x4728 &&
    offsetof(PharaohScenarioPlayerRuntime, temple_complex_building_id) == 0x472c &&
    offsetof(PharaohScenarioPlayerRuntime, monument_definition_ids) == 0x4730 &&
    offsetof(PharaohScenarioPlayerRuntime, monument_building_ids) == 0x473c &&
    offsetof(PharaohScenarioPlayerRuntime, houses_requiring_more_courthouse) == 0x4748 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_any_courthouse) == 0x474c &&
    offsetof(PharaohScenarioPlayerRuntime, plague_house_count) == 0x4750 &&
    offsetof(PharaohScenarioPlayerRuntime, special_expenses_previous_year) == 0x4754 &&
    offsetof(PharaohScenarioPlayerRuntime, special_expenses_current_year) == 0x4758 &&
    offsetof(PharaohScenarioPlayerRuntime, advice_advisor) == 0x4768 &&
    offsetof(PharaohScenarioPlayerRuntime, imports_current_year) == 0x476c &&
    offsetof(PharaohScenarioPlayerRuntime, imports_previous_year) == 0x4770 &&
    offsetof(PharaohScenarioPlayerRuntime, imports_accumulator) == 0x4774 &&
    offsetof(PharaohScenarioPlayerRuntime, exports_current_year) == 0x4778 &&
    offsetof(PharaohScenarioPlayerRuntime, exports_previous_year) == 0x477c &&
    offsetof(PharaohScenarioPlayerRuntime, exports_accumulator) == 0x4780 &&
    offsetof(PharaohScenarioPlayerRuntime, festival_events_current_year) == 0x4784 &&
    offsetof(PharaohScenarioPlayerRuntime, festival_square_x) == 0x47a0 &&
    offsetof(PharaohScenarioPlayerRuntime, festival_square_y) == 0x47a4 &&
    offsetof(PharaohScenarioPlayerRuntime, difficulty) == 0x47a8 &&
    offsetof(PharaohScenarioPlayerRuntime, gold_income_previous_year) == 0x47ac &&
    offsetof(PharaohScenarioPlayerRuntime, gold_income_current_year) == 0x47b0 &&
    offsetof(PharaohScenarioPlayerRuntime, effect_timer_47b4) == 0x47b4 &&
    offsetof(PharaohScenarioPlayerRuntime, god_happy_ankhs) == 0x4816 &&
    offsetof(PharaohScenarioPlayerRuntime, granary_food_totals) == 0x483c &&
    offsetof(PharaohScenarioPlayerRuntime, resources_withdrawn) == 0x4860 &&
    offsetof(PharaohScenarioPlayerRuntime, resources_stored) == 0x48f0 &&
    offsetof(PharaohScenarioPlayerRuntime, ra_trade_bonus_months) == 0x4984 &&
    offsetof(PharaohScenarioPlayerRuntime, ra_trade_penalty_months) == 0x4986 &&
    offsetof(PharaohScenarioPlayerRuntime, ra_trade_minor_penalty_months) == 0x4988 &&
    offsetof(PharaohScenarioPlayerRuntime, force_request_resolution) == 0x498c &&
    offsetof(PharaohScenarioPlayerRuntime, temple_god_bonus) == 0x4990 &&
    offsetof(PharaohScenarioPlayerRuntime, osiris_double_farm_yield) == 0x4994 &&
    offsetof(PharaohScenarioPlayerRuntime, osiris_flood_destroys_farms) == 0x4998 &&
    offsetof(PharaohScenarioPlayerRuntime, salary_enabled) == 0x499c &&
    offsetof(PharaohScenarioPlayerRuntime, boats_out) == 0x49a0 &&
    offsetof(PharaohScenarioPlayerRuntime, sphinx_stage_before_delete) == 0x49d4 &&
    offsetof(PharaohScenarioPlayerRuntime, reserved_wait_flag) == 0x4820 &&
    offsetof(PharaohScenarioPlayerRuntime, reserved_wait_months) == 0x4828 &&
    sizeof(PharaohScenarioPlayerRuntime) == 0x49d8, "native player record layout");

_Static_assert(
    offsetof(PharaohScenarioPlayerRuntime, room_in_houses) == 0x38 &&
    offsetof(PharaohScenarioPlayerRuntime, refused_immigrants_today) == 0x2728 &&
    offsetof(PharaohScenarioPlayerRuntime, migration_percentage) == 0x272c &&
    offsetof(PharaohScenarioPlayerRuntime, migration_newcomers) == 0x273c &&
    offsetof(PharaohScenarioPlayerRuntime, migration_state) == 0x2740 &&
    offsetof(PharaohScenarioPlayerRuntime, trade_status) == 0x2826 &&
    offsetof(PharaohScenarioPlayerRuntime, trade_amount_hundreds) == 0x286e &&
    offsetof(PharaohScenarioPlayerRuntime, resource_stockpiled) == 0x2a88 &&
    offsetof(PharaohScenarioPlayerRuntime, treasury_copy) == 0x2cbc &&
    offsetof(PharaohScenarioPlayerRuntime, selected_rating) == 0x4430 &&
    offsetof(PharaohScenarioPlayerRuntime, festival_god_choice) == 0x44f0 &&
    offsetof(PharaohScenarioPlayerRuntime, festival_grand_unavailable) == 0x4514 &&
    offsetof(PharaohScenarioPlayerRuntime, festival_wait_a) == 0x4528 &&
    offsetof(PharaohScenarioPlayerRuntime, festival_wait_b) == 0x452c &&
    offsetof(PharaohScenarioPlayerRuntime, sentiment_low_mood_cause) == 0x4540 &&
    offsetof(PharaohScenarioPlayerRuntime, food_monthly_need) == 0x45ac &&
    offsetof(PharaohScenarioPlayerRuntime, enemy_presence_ticks) == 0x4634 &&
    offsetof(PharaohScenarioPlayerRuntime, kingdom_soldiers_present) == 0x4644 &&
    offsetof(PharaohScenarioPlayerRuntime, military_counts) == 0x4665 &&
    offsetof(PharaohScenarioPlayerRuntime, soldiers) == 0x4678 &&
    offsetof(PharaohScenarioPlayerRuntime, city_state_word) == 0x471c &&
    offsetof(PharaohScenarioPlayerRuntime, monument_building_ids) == 0x473c &&
    offsetof(PharaohScenarioPlayerRuntime, special_expenses_current_year) == 0x4758 &&
    offsetof(PharaohScenarioPlayerRuntime, crime_level) == 0x4760 &&
    offsetof(PharaohScenarioPlayerRuntime, criminals) == 0x4764 &&
    offsetof(PharaohScenarioPlayerRuntime, advice_advisor) == 0x4768 &&
    offsetof(PharaohScenarioPlayerRuntime, menu_table_value_479c) == 0x479c &&
    offsetof(PharaohScenarioPlayerRuntime, festival_square_x) == 0x47a0 &&
    offsetof(PharaohScenarioPlayerRuntime, festival_square_placed) == 0x4814 &&
    offsetof(PharaohScenarioPlayerRuntime, resource_scroll) == 0x4834 &&
    offsetof(PharaohScenarioPlayerRuntime, salary) == 0x2c98 &&
    offsetof(PharaohScenarioPlayerRuntime, resource_list_filter) == 0x49cc &&
    offsetof(PharaohScenarioPlayerRuntime, personal_savings) == 0x4450 &&
    offsetof(PharaohScenarioPlayerRuntime, carried_income_current_year) == 0x4458 &&
    offsetof(PharaohScenarioPlayerRuntime, donation_amount) == 0x445c &&
    offsetof(PharaohScenarioPlayerRuntime, countdown_value) == 0x44d4 &&
    offsetof(PharaohScenarioPlayerRuntime, gift_choice) == 0x4558 &&
    offsetof(PharaohScenarioPlayerRuntime, gift_count) == 0x4560 &&
    offsetof(PharaohScenarioPlayerRuntime, gift_name_index) == 0x4568 &&
    offsetof(PharaohScenarioPlayerRuntime, gift_cost) == 0x4574 &&
    offsetof(PharaohScenarioPlayerRuntime, salary_enabled) == 0x499c &&
    offsetof(PharaohScenarioPlayerRuntime, sphinx_stage) == 0x433a &&
    offsetof(PharaohScenarioPlayerRuntime, months_since_festival) == 0x438c &&
    offsetof(PharaohScenarioPlayerRuntime, festival_costs) == 0x4504,
    "native player record fields of the advisors");

#endif
