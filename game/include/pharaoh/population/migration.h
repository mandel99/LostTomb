#ifndef PHARAOH_POPULATION_MIGRATION_H
#define PHARAOH_POPULATION_MIGRATION_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/building/allocation.h"
#include "pharaoh/building/housing_warnings.h"
#include "pharaoh/building/model_types.h"
#include "pharaoh/map/building_tiles.h"
#include "pharaoh/population/displaced.h"
#include "pharaoh/ui/city_message_publish.h"
#include "pharaoh/walker/create.h"

enum {
    PHARAOH_MIGRATION_GROUP_SIZE = 4,
    PHARAOH_MIGRATION_LARGE_ROOM = 8,
    PHARAOH_MIGRATION_EMIGRATION_LEVELS = 10,
    PHARAOH_MIGRATION_ARRIVAL_DELAY = 10,
    PHARAOH_MIGRATION_DELAY_MASK = 0x7f,
    PHARAOH_MIGRATION_WALKER_IMMIGRANT = 1,
    PHARAOH_MIGRATION_WALKER_EMIGRANT = 2,
    PHARAOH_MIGRATION_BUILDING_DELETED = 2,
    PHARAOH_MIGRATION_ACTION_CREATED = 8,
    PHARAOH_MIGRATION_WALKER_ALIVE = 1,
    PHARAOH_MIGRATION_SECOND_PLAYER = 1
};

/* Typed view of the native 0x108-byte building record fields used here. */
typedef struct PharaohMigrationHouse {
    uint8_t state;
    uint8_t reserved_01[3];
    uint8_t house_is_merged;
    uint8_t house_size;
    int16_t x;
    int16_t y;
    uint8_t reserved_0a[8];
    int16_t subtype;
    uint8_t reserved_14[8];
    int16_t house_population;
    int16_t house_population_room;
    int16_t distance_from_entry;
    int16_t house_highest_population;
    uint8_t reserved_24[0x0a];
    int16_t immigrant_walker_id;
    uint8_t reserved_30[0x1d];
    uint8_t house_walker_generation_delay;
    uint8_t reserved_4e[0x39];
    uint8_t house_is_sick;
    uint8_t reserved_88[0x108 - 0x88];
} PharaohMigrationHouse;

_Static_assert(sizeof(PharaohMigrationHouse) == 0x108 &&
    offsetof(PharaohMigrationHouse, x) == 0x06 &&
    offsetof(PharaohMigrationHouse, subtype) == 0x12 &&
    offsetof(PharaohMigrationHouse, house_population) == 0x1c &&
    offsetof(PharaohMigrationHouse, house_highest_population) == 0x22 &&
    offsetof(PharaohMigrationHouse, immigrant_walker_id) == 0x2e &&
    offsetof(PharaohMigrationHouse, house_walker_generation_delay) == 0x4d &&
    offsetof(PharaohMigrationHouse, house_is_sick) == 0x87,
    "native migration building fields");

/* Typed view of the native 0x49D8-byte city/player bank fields used here. */
typedef struct PharaohMigrationCity {
    uint8_t reserved_0000[2];
    uint8_t in_use;
    uint8_t reserved_0003[0x0d];
    int32_t sentiment;
    uint8_t reserved_0014[4];
    int32_t health;
    uint8_t reserved_001c[8];
    int32_t population;
    int32_t previous_population;
    uint8_t reserved_002c[8];
    int32_t total_capacity;
    int32_t room_in_houses;
    uint8_t reserved_003c[0x25c4 - 0x3c];
    int16_t people_at_age[100];
    uint8_t reserved_268c[0x26dc - 0x268c];
    int32_t births_this_year;
    int32_t deaths_this_year;
    int32_t yearly_reset_26e4;
    int32_t immigration_amount_per_batch;
    int32_t emigration_amount_per_batch;
    int32_t emigration_queue;
    int32_t immigration_queue;
    uint8_t reserved_26f8[4];
    int32_t population_last_change;
    int32_t average_population;
    int32_t cumulative_population;
    uint8_t reserved_2708[8];
    int32_t years_counted;
    int32_t yearly_update_requested;
    uint8_t reserved_2718[8];
    int32_t immigrated_today;
    int32_t emigrated_today;
    int32_t refused_immigrants_today;
    int32_t migration_percentage;
    uint8_t reserved_2730[4];
    int32_t emigration_duration;
    int32_t immigration_duration;
    int32_t migration_newcomers;
    uint8_t reserved_2740[0x2778 - 0x2740];
    int16_t entry_point_x;
    int16_t entry_point_y;
    uint8_t reserved_277c[0x2b20 - 0x277c];
    int32_t lower_class_percentage;
    int32_t working_age_population;
    int32_t workforce;
    uint8_t reserved_2b2c[0x4634 - 0x2b2c];
    int32_t enemies;
    uint8_t reserved_4638[0x4644 - 0x4638];
    int32_t kingdom_soldiers;
    uint8_t reserved_4648[0x469c - 0x4648];
    int32_t highest_population;
    uint8_t reserved_46a0[0x49d8 - 0x46a0];
} PharaohMigrationCity;

_Static_assert(sizeof(PharaohMigrationCity) == 0x49d8 &&
    offsetof(PharaohMigrationCity, sentiment) == 0x10 &&
    offsetof(PharaohMigrationCity, population) == 0x24 &&
    offsetof(PharaohMigrationCity, total_capacity) == 0x34 &&
    offsetof(PharaohMigrationCity, immigration_amount_per_batch) == 0x26e8 &&
    offsetof(PharaohMigrationCity, immigrated_today) == 0x2720 &&
    offsetof(PharaohMigrationCity, migration_percentage) == 0x272c &&
    offsetof(PharaohMigrationCity, emigration_duration) == 0x2734 &&
    offsetof(PharaohMigrationCity, migration_newcomers) == 0x273c &&
    offsetof(PharaohMigrationCity, entry_point_x) == 0x2778 &&
    offsetof(PharaohMigrationCity, enemies) == 0x4634 &&
    offsetof(PharaohMigrationCity, kingdom_soldiers) == 0x4644 &&
    offsetof(PharaohMigrationCity, people_at_age) == 0x25c4 &&
    offsetof(PharaohMigrationCity, population_last_change) == 0x26fc &&
    offsetof(PharaohMigrationCity, highest_population) == 0x469c &&
    offsetof(PharaohMigrationCity, health) == 0x18 &&
    offsetof(PharaohMigrationCity, births_this_year) == 0x26dc &&
    offsetof(PharaohMigrationCity, emigration_queue) == 0x26f0 &&
    offsetof(PharaohMigrationCity, average_population) == 0x2700 &&
    offsetof(PharaohMigrationCity, years_counted) == 0x2710 &&
    offsetof(PharaohMigrationCity, yearly_update_requested) == 0x2714 &&
    offsetof(PharaohMigrationCity, lower_class_percentage) == 0x2b20,
    "native migration city fields");

typedef struct PharaohMigrationContext {
    PharaohMigrationHouse *buildings;
    const int32_t *highest_building_id;     /* 0x0078D790 */
    PharaohMigrationCity *cities;           /* 0x00EA1870, player records */
    const uint32_t *current_player;         /* 0x00EAAC28 */
    const PharaohHouseModel *house_models;  /* 0x0070CDCC */
    /* Native shared large building list, its size and its scan cursor. */
    int16_t *house_ids;                     /* 0x0078E178 */
    int32_t *house_count;                   /* 0x0078D83C */
    int32_t *house_index;                   /* 0x0078D840 */
    PharaohWalkerCreateContext *walker_create;
    const PharaohHousingWarningContext *warnings;
    /* Census age pool shared with the displaced-population owner. */
    const uint32_t *random_pool;            /* 0x00D3B1C8 */
    const int32_t *random_pool_index;       /* 0x00D3B1C4 */
    PharaohBuildingAllocationContext *allocation;
    PharaohMapBuildingTilesContext *tiles;
    const PharaohDisplacedPopulationContext *displaced;
    const int32_t *birth_rates;             /* 0x005E49AC, per age decade */
    const int32_t (*death_rates)[10];       /* 0x005E49D4, [health / 10][decade] */
    uint8_t *population_milestones;         /* 0x00E951C5, 9 shown flags */
    const PharaohCityMessagePublishContext *messages;
} PharaohMigrationContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void pharaoh_housing_rebuild_capacity(PharaohMigrationContext *context);       /* 0x00458440 */
void PopulationManagerProcessImmigration(
    PharaohMigrationContext *context, int32_t requested);                       /* 0x00458950 */
void PopulationManagerProcessEmigration(
    PharaohMigrationContext *context, int32_t requested);                       /* 0x00458B60 */
void pharaoh_migration_create_immigrants(
    PharaohMigrationContext *context, int32_t building_id, uint8_t people);     /* 0x00458D00 */
void PopulationManagerUpdateMigration(
    PharaohMigrationContext *context, int32_t player_id);                       /* 0x004E8F80 */
void pharaoh_migration_create_emigrants(
    PharaohMigrationContext *context, int32_t building_id, int32_t people);     /* 0x00458D80 */
void pharaoh_city_population_change(
    PharaohMigrationContext *context, int32_t player_id, int32_t change);       /* 0x004E90F0 */
void PopulationManagerHandleHouseOverpopulation(PharaohMigrationContext *context);  /* 0x00459070 */
void PopulationManagerPopulationAgeing(PharaohMigrationContext *context);          /* 0x004E8650 */
void PopulationManagerPopulationBirths(PharaohMigrationContext *context);          /* 0x004E8720 */
void pharaoh_population_update_workforce(PharaohMigrationContext *context);    /* 0x00458880 */
void PopulationManagerMonthlyUpdate(PharaohMigrationContext *context);               /* 0x00458540 */

#endif
