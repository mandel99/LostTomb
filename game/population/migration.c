#include "pharaoh/population/migration.h"

#include "pharaoh/building/type_queries.h"
#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/core/percentage_scale.h"
#include "pharaoh/population/culture_metrics.h"
#include "pharaoh/runtime/native_leaf_queries.h"
#include "pharaoh/population/age_counts.h"
#include "pharaoh/ui/message_ids.h"

/* Native callees of other functions in this file stay separate calls, as in
   the original, instead of being inlined into their callers. */
#define PHARAOH_MIGRATION_OUT_OF_LINE __declspec(noinline)

_Static_assert(sizeof(PharaohMigrationHouse) == sizeof(PharaohBuildingTypeRecord),
    "migration view covers the shared building record");
_Static_assert(offsetof(PharaohWalkerQueryRecord, state) == 0x0e &&
    offsetof(PharaohWalkerQueryRecord, wait_ticks) == 0x36 &&
    offsetof(PharaohWalkerQueryRecord, action_state) == 0x38 &&
    offsetof(PharaohWalkerQueryRecord, related_building_id_5c) == 0x5c &&
    offsetof(PharaohWalkerQueryRecord, displaced_people) == 0x64,
    "native migrant walker fields");

static PharaohMigrationCity *current_city(const PharaohMigrationContext *context)
{
    return &context->cities[*context->current_player];
}

/* 0x00458440: refresh the house list and per-house room/capacity totals. */
void pharaoh_housing_rebuild_capacity(PharaohMigrationContext *context)
{
    enum { MERGED_HOUSE_TILE_COUNT = 4 };
    PharaohMigrationCity *second = &context->cities[PHARAOH_MIGRATION_SECOND_PLAYER];
    uint32_t count;

    pharaoh_population_clear_player2_capacity(second->in_use,
        &second->total_capacity, &second->room_in_houses);
    pharaoh_house_population_rebuild_list(
        (const PharaohBuildingTypeRecord *)context->buildings,
        *context->highest_building_id, context->house_ids, context->house_count);
    count = (uint32_t)*context->house_count;
    *context->house_index = 0;
    if ((int32_t)count <= 0) {
        return;
    }
    *context->house_index = (int32_t)count;
    for (uint32_t index = 0; index < count; ++index) {
        PharaohMigrationHouse *house = &context->buildings[context->house_ids[index]];
        PharaohMigrationCity *city;
        uint32_t capacity, room;

        house->house_population_room = 0;
        if (house->distance_from_entry <= 0) {
            continue;
        }
        capacity = (uint32_t)context->house_models[house->subtype].max_people;
        if (house->house_is_merged) {
            capacity *= MERGED_HOUSE_TILE_COUNT;
        }
        city = current_city(context);
        room = capacity - (uint32_t)(int32_t)house->house_population;
        /* Native counters add modulo 32 bits. */
        city->total_capacity = (int32_t)((uint32_t)city->total_capacity + capacity);
        city->room_in_houses = (int32_t)((uint32_t)city->room_in_houses + room);
        if (!house->house_is_sick) {
            house->house_population_room = (int16_t)room;
        }
        if (house->house_population > house->house_highest_population) {
            house->house_highest_population = house->house_population;
        }
    }
}

/* 0x00458D00 */
PHARAOH_MIGRATION_OUT_OF_LINE void pharaoh_migration_create_immigrants(
    PharaohMigrationContext *context, int32_t building_id, uint8_t people)
{
    uint32_t player_id = *context->current_player;
    const PharaohMigrationCity *city = &context->cities[player_id];
    int32_t walker_id = pharaoh_walker_create(context->walker_create,
        (uint8_t)player_id, PHARAOH_MIGRATION_WALKER_IMMIGRANT,
        city->entry_point_x, city->entry_point_y, 0);
    PharaohMigrationHouse *house = &context->buildings[building_id];
    PharaohWalkerQueryRecord *walker = &context->walker_create->walkers[walker_id];
    uint8_t delay;

    house->immigrant_walker_id = (int16_t)walker_id;
    delay = house->house_walker_generation_delay & PHARAOH_MIGRATION_DELAY_MASK;
    walker->action_state = PHARAOH_MIGRATION_ACTION_CREATED;
    walker->related_building_id_5c = (int16_t)building_id;
    walker->wait_ticks = (int16_t)(delay + PHARAOH_MIGRATION_ARRIVAL_DELAY);
    walker->displaced_people = people;
}

/* 0x00458950 */
PHARAOH_MIGRATION_OUT_OF_LINE void PopulationManagerProcessImmigration(
    PharaohMigrationContext *context, int32_t requested)
{
    uint32_t count = (uint32_t)*context->house_count;
    uint32_t index = 0;
    uint32_t remaining = (uint32_t)requested;
    PharaohMigrationCity *city;
    uint32_t daily_total;

    if ((int32_t)count > 0 && (int32_t)remaining > 0) {
        do {
            PharaohMigrationHouse *house = &context->buildings[context->house_ids[index++]];
            int32_t walker_id = house->immigrant_walker_id;
            if (walker_id && context->walker_create->walkers[walker_id].state !=
                    PHARAOH_MIGRATION_WALKER_ALIVE) {
                house->immigrant_walker_id = 0;
            }
            count = (uint32_t)*context->house_count;
        } while ((int32_t)index < (int32_t)count);
    }

    /* Native empty-house pass is unreachable: positive requests exhaust the
       cleanup scan and nonpositive requests fail its remaining gate. */
    index = 0;
    if ((int32_t)count > 0) {
        while ((int32_t)remaining > 0) {
            int32_t building_id = context->house_ids[index++];
            PharaohMigrationHouse *house = &context->buildings[building_id];
            *context->house_index = (int32_t)index;
            if (house->distance_from_entry > 0 &&
                house->house_population_room >= PHARAOH_MIGRATION_LARGE_ROOM &&
                !house->immigrant_walker_id) {
                if ((int32_t)remaining > PHARAOH_MIGRATION_GROUP_SIZE) {
                    pharaoh_migration_create_immigrants(context, building_id,
                        PHARAOH_MIGRATION_GROUP_SIZE);
                    remaining -= PHARAOH_MIGRATION_GROUP_SIZE;
                } else {
                    pharaoh_migration_create_immigrants(context, building_id,
                        (uint8_t)remaining);
                    remaining = 0;
                }
                index = (uint32_t)*context->house_index;
            }
            count = (uint32_t)*context->house_count;
            if ((int32_t)index >= (int32_t)count) {
                break;
            }
        }
    }
    index = 0;
    *context->house_index = 0;
    if ((int32_t)count > 0) {
        while ((int32_t)remaining > 0) {
            int32_t building_id = context->house_ids[index++];
            PharaohMigrationHouse *house = &context->buildings[building_id];
            *context->house_index = (int32_t)index;
            if (house->distance_from_entry > 0) {
                int32_t space = house->house_population_room;
                if (space > 0 && !house->immigrant_walker_id) {
                    if ((int32_t)remaining > space) {
                        pharaoh_migration_create_immigrants(context, building_id,
                            (uint8_t)space);
                        remaining -= (uint32_t)space;
                    } else {
                        pharaoh_migration_create_immigrants(context, building_id,
                            (uint8_t)remaining);
                        remaining = 0;
                    }
                }
            }
            index = (uint32_t)*context->house_index;
            count = (uint32_t)*context->house_count;
            if ((int32_t)index >= (int32_t)count) {
                break;
            }
        }
    }
    city = current_city(context);
    daily_total = (uint32_t)city->immigrated_today + (uint32_t)requested - remaining;
    city->immigrated_today = (int32_t)daily_total;
    /* The original adds the updated daily total, not only this call's delta. */
    city->migration_newcomers = (int32_t)((uint32_t)city->migration_newcomers + daily_total);
    if (remaining && (uint32_t)requested == remaining) {
        city->refused_immigrants_today =
            (int32_t)((uint32_t)city->refused_immigrants_today + remaining);
    }
}

/* 0x00458B60 */
PHARAOH_MIGRATION_OUT_OF_LINE void PopulationManagerProcessEmigration(
    PharaohMigrationContext *context, int32_t requested)
{
    uint32_t remaining = (uint32_t)requested;
    PharaohMigrationCity *city;

    for (uint32_t level = 0; (int32_t)remaining > 0 &&
            level < PHARAOH_MIGRATION_EMIGRATION_LEVELS; ++level) {
        uint32_t count = (uint32_t)*context->house_count;
        uint32_t index = 0;
        *context->house_index = 0;
        if ((int32_t)count <= 0) {
            continue;
        }
        while ((int32_t)remaining > 0) {
            int32_t building_id = context->house_ids[index++];
            const PharaohMigrationHouse *house = &context->buildings[building_id];
            int32_t people;
            *context->house_index = (int32_t)index;
            people = house->house_population;
            if (people > 0 && house->subtype == (int32_t)level) {
                if (people >= PHARAOH_MIGRATION_GROUP_SIZE) {
                    people = PHARAOH_MIGRATION_GROUP_SIZE;
                }
                if ((int32_t)remaining > people) {
                    pharaoh_migration_create_emigrants(context, building_id, people);
                    remaining -= (uint32_t)people;
                } else {
                    pharaoh_migration_create_emigrants(context, building_id,
                        (int32_t)remaining);
                    remaining = 0;
                }
            }
            index = (uint32_t)*context->house_index;
            count = (uint32_t)*context->house_count;
            if ((int32_t)index >= (int32_t)count) {
                break;
            }
        }
    }
    city = current_city(context);
    city->emigrated_today =
        (int32_t)((uint32_t)city->emigrated_today + (uint32_t)requested - remaining);
}

/* 0x004E90F0: apply a census change and recount the city population. */
PHARAOH_MIGRATION_OUT_OF_LINE void pharaoh_city_population_change(
    PharaohMigrationContext *context, int32_t player_id, int32_t change)
{
    PharaohMigrationCity *city = &context->cities[player_id];
    int32_t total = 0;

    city->population_last_change = change;
    if (change < 0) {
        pharaoh_population_remove_from_census(city->people_at_age, -change,
            context->random_pool, *context->random_pool_index);
    } else if (change > 0) {
        pharaoh_population_add_to_census(city->people_at_age, change,
            context->random_pool, *context->random_pool_index);
    }
    city->population = 0;
    for (int32_t age = 0; age < PHARAOH_CENSUS_AGE_COUNT; ++age) {
        total = (int32_t)((uint32_t)city->population + (uint32_t)(int32_t)city->people_at_age[age]);
        city->population = total;
    }
    if (city->highest_population < total) {
        city->highest_population = total;
    }
}

/* 0x00458D80 */
PHARAOH_MIGRATION_OUT_OF_LINE void pharaoh_migration_create_emigrants(
    PharaohMigrationContext *context, int32_t building_id, int32_t people)
{
    PharaohMigrationHouse *house = &context->buildings[building_id];
    PharaohWalkerQueryRecord *walker;
    int32_t walker_id;

    pharaoh_city_population_change(context, (int32_t)*context->current_player, -people);
    if (people < house->house_population) {
        house->house_population = (int16_t)(house->house_population - (int16_t)people);
    } else {
        house->house_population = 0;
        pharaoh_house_change_to_vacant_lots(context->allocation, context->tiles, building_id);
    }
    /* Cleanup can change the house coordinates and the current player. */
    walker_id = pharaoh_walker_create(context->walker_create,
        (uint8_t)*context->current_player, PHARAOH_MIGRATION_WALKER_EMIGRANT,
        house->x, house->y, 0);
    walker = &context->walker_create->walkers[walker_id];
    walker->action_state = PHARAOH_MIGRATION_ACTION_CREATED;
    walker->wait_ticks = 0;
    walker->displaced_people = (uint8_t)people;
}

/* 0x00459070: houses with negative room push the excess out as displaced people. */
void PopulationManagerHandleHouseOverpopulation(PharaohMigrationContext *context)
{
    int32_t index = 0;

    *context->house_index = 0;
    if (*context->house_count <= 0) {
        return;
    }
    do {
        PharaohMigrationHouse *house = &context->buildings[context->house_ids[index]];
        int16_t room = house->house_population_room;
        *context->house_index = index + 1;
        if (room < 0) {
            pharaoh_city_spawn_displaced_population(context->displaced,
                (int32_t)*context->current_player, house->x, house->y, -(int32_t)room);
            if (-(int32_t)room < (int32_t)house->house_population) {
                house->house_population = (int16_t)(house->house_population + room);
            } else {
                house->state = PHARAOH_MIGRATION_BUILDING_DELETED;
            }
        }
        index = *context->house_index;
    } while (*context->house_index < *context->house_count);
}

/* 0x004E8F80: monthly migration percentage and batch sizes from sentiment. */
PHARAOH_MIGRATION_OUT_OF_LINE void PopulationManagerUpdateMigration(
    PharaohMigrationContext *context, int32_t player_id)
{
    enum {
        POPULATION_LIMIT = 200000,
        SOLDIER_LIMIT = 3,
        MINIMUM_EMIGRATION_POPULATION = 101,
        BASE_BATCH_SIZE = 12,
        OPPOSITE_DIRECTION_DELAY = 2
    };
    PharaohMigrationCity *city = &context->cities[player_id];
    const int32_t previous = city->migration_percentage;
    const int32_t sentiment = city->sentiment;
    const PharaohMigrationCity *current;
    int32_t percentage;
    uint32_t soldiers;

    if (sentiment >= 71) {
        percentage = 100;
    } else if (sentiment >= 61) {
        percentage = 75;
    } else if (sentiment >= 50) {
        percentage = 50;
    } else if (sentiment >= 41) {
        percentage = 0;
    } else if (sentiment >= 31) {
        percentage = -10;
    } else {
        percentage = sentiment >= 21 ? -25 : -50;
    }
    city->migration_percentage = percentage;
    current = current_city(context);
    city->emigration_amount_per_batch = 0;
    city->immigration_amount_per_batch = 0;

    if (current->population >= POPULATION_LIMIT) {
        city->migration_percentage = 0;
        return;
    }
    soldiers = (uint32_t)current->kingdom_soldiers + (uint32_t)current->enemies;
    if ((int32_t)soldiers > SOLDIER_LIMIT && city->migration_percentage > 0) {
        city->migration_percentage = 0;
        return;
    }
    percentage = city->migration_percentage;
    if (percentage > 0) {
        if (city->immigration_duration) {
            city->immigration_duration =
                (int32_t)((uint32_t)city->immigration_duration - 1u);
            return;
        }
        city->immigration_amount_per_batch =
            pharaoh_adjust_by_percentage(BASE_BATCH_SIZE, percentage);
        city->emigration_duration = OPPOSITE_DIRECTION_DELAY;
    } else if (percentage < 0) {
        if (city->emigration_duration) {
            city->emigration_duration =
                (int32_t)((uint32_t)city->emigration_duration - 1u);
            return;
        }
        if (city->population < MINIMUM_EMIGRATION_POPULATION) {
            return;
        }
        city->emigration_amount_per_batch = pharaoh_adjust_by_percentage(
            BASE_BATCH_SIZE, (int32_t)(0u - (uint32_t)percentage));
        city->immigration_duration = OPPOSITE_DIRECTION_DELAY;
    }
    if (previous != city->migration_percentage) {
        pharaoh_housing_migration_post_message(context->warnings, 0);
    }
}

/* Prefix views of the same native city bank used by existing clean owners. */
static PharaohHousePopulationPlayerMetrics *metrics_of(PharaohMigrationCity *city)
{
    return (PharaohHousePopulationPlayerMetrics *)(void *)city;
}

static volatile PharaohPopulationLeafPlayer *leaf_players(PharaohMigrationContext *context)
{
    /* The leaf view starts 4 bytes before people_at_age in each city record. */
    return (volatile PharaohPopulationLeafPlayer *)(void *)((uint8_t *)context->cities +
        offsetof(PharaohMigrationCity, people_at_age) - 4);
}

_Static_assert(offsetof(PharaohPopulationLeafPlayer, people_at_age) == 4 &&
    sizeof(PharaohPopulationLeafPlayer) == sizeof(PharaohMigrationCity),
    "leaf player view shares the city stride");

/* 0x004E8650: age everybody one year, then remove deaths per decade. */
PHARAOH_MIGRATION_OUT_OF_LINE void PopulationManagerPopulationAgeing(PharaohMigrationContext *context)
{
    PharaohMigrationCity *city = current_city(context);
    int32_t carry = city->people_at_age[99];

    for (int32_t age = 99; age > 0; --age) {
        city->people_at_age[age] = city->people_at_age[age - 1];
    }
    city->people_at_age[0] = 0;
    city->deaths_this_year = 0;
    for (int32_t decade = 9; decade >= 0; --decade) {
        int32_t amount;
        city = current_city(context);
        amount = pharaoh_adjust_by_percentage(
            pharaoh_population_age_group(city->people_at_age, decade),
            context->death_rates[city->health / 10][decade]);
        amount = pharaoh_house_population_remove(
            (PharaohBuildingTypeRecord *)context->buildings, metrics_of(city), amount + carry);
        pharaoh_population_remove_from_decade(leaf_players(context),
            (int32_t)*context->current_player, decade, amount);
        carry = 0;
        city = current_city(context);
        city->deaths_this_year = (int32_t)((uint32_t)city->deaths_this_year + (uint32_t)amount);
    }
}

/* 0x004E8720: add births per decade to the newborn age slot. */
PHARAOH_MIGRATION_OUT_OF_LINE void PopulationManagerPopulationBirths(PharaohMigrationContext *context)
{
    current_city(context)->births_this_year = 0;
    for (int32_t group = 9; group >= 0; --group) {
        PharaohMigrationCity *city = current_city(context);
        int32_t added = pharaoh_adjust_by_percentage(
            pharaoh_population_age_group(city->people_at_age, group),
            context->birth_rates[group]);
        added = pharaoh_house_population_add((PharaohBuildingTypeRecord *)context->buildings,
            context->house_models, metrics_of(city), added);
        city = current_city(context);
        city->people_at_age[0] = (int16_t)(city->people_at_age[0] + (int16_t)added);
        city->births_this_year = (int32_t)((uint32_t)city->births_this_year + (uint32_t)added);
    }
}

/* 0x00458880: lower-class share, working-age people and workforce. */
PHARAOH_MIGRATION_OUT_OF_LINE void pharaoh_population_update_workforce(PharaohMigrationContext *context)
{
    enum { LOWER_CLASS_LEVELS = 14, WORKING_AGE_PERCENT = 60 };
    const int32_t count = *context->house_count;
    int32_t lower = 0, upper = 0, value;
    PharaohMigrationCity *city;

    *context->house_index = 0;
    if (count > 0) {
        *context->house_index = count;
        for (int32_t index = 0; index < count; ++index) {
            const PharaohMigrationHouse *house = &context->buildings[context->house_ids[index]];
            if (house->house_population > 0) {
                if (house->subtype < LOWER_CLASS_LEVELS) {
                    lower += house->house_population;
                } else {
                    upper += house->house_population;
                }
            }
        }
    }
    value = pharaoh_scale_value_to_percent(lower, upper + lower).value;
    city = current_city(context);
    city->lower_class_percentage = value;
    value = pharaoh_population_working_age(city->people_at_age);
    city->working_age_population = value;
    value = pharaoh_adjust_by_percentage(value, WORKING_AGE_PERCENT);
    city->working_age_population = value;
    city->workforce = pharaoh_adjust_by_percentage(value, city->lower_class_percentage);
}

/* Batches under four people accumulate until they reach a full group. */
static void run_batch(PharaohMigrationContext *context, int32_t *queue, int32_t amount,
    void (*allocate)(PharaohMigrationContext *, int32_t))
{
    enum { MINIMUM_BATCH = 4 };
    if (amount <= 0) {
        return;
    }
    if (amount >= MINIMUM_BATCH) {
        allocate(context, amount);
        return;
    }
    amount += *queue;
    if (amount < MINIMUM_BATCH) {
        *queue = amount;
        return;
    }
    allocate(context, amount);
    *queue = 0;
}

/* 0x00458540: monthly migration tick, yearly aging and population milestones. */
void PopulationManagerMonthlyUpdate(PharaohMigrationContext *context)
{
    static const int32_t milestones[9] = {
        500, 1000, 2000, 3000, 5000, 10000, 15000, 20000, 25000 };
    PharaohMigrationCity *city;

    PopulationManagerUpdateMigration(context, (int32_t)*context->current_player);
    city = current_city(context);
    city->immigrated_today = 0;
    city->emigrated_today = 0;
    city->refused_immigrants_today = 0;
    run_batch(context, &city->immigration_queue, city->immigration_amount_per_batch,
        PopulationManagerProcessImmigration);
    city = current_city(context);
    run_batch(context, &city->emigration_queue, city->emigration_amount_per_batch,
        PopulationManagerProcessEmigration);
    city = current_city(context);
    city->immigration_amount_per_batch = 0;
    city->emigration_amount_per_batch = 0;
    if (city->yearly_update_requested != 0) {
        PharaohPopulationYearlyState yearly;
        PopulationManagerPopulationAgeing(context);
        PopulationManagerPopulationBirths(context);
        /* The normalized yearly owner works on a marshalled copy of its fields. */
        city = current_city(context);
        yearly.population = city->population;
        yearly.previous_population = city->previous_population;
        for (int32_t age = 0; age < 100; ++age) {
            yearly.age_counts[age] = city->people_at_age[age];
        }
        yearly.yearly_reset_26e4 = city->yearly_reset_26e4;
        yearly.average_population = city->average_population;
        yearly.cumulative_population = city->cumulative_population;
        yearly.years_counted = city->years_counted;
        yearly.yearly_reset_2714 = city->yearly_update_requested;
        yearly.highest_population = city->highest_population;
        pharaoh_population_rebuild_yearly_totals(&yearly);
        city->population = yearly.population;
        city->previous_population = yearly.previous_population;
        city->yearly_reset_26e4 = yearly.yearly_reset_26e4;
        city->average_population = yearly.average_population;
        city->cumulative_population = yearly.cumulative_population;
        city->years_counted = yearly.years_counted;
        city->yearly_update_requested = yearly.yearly_reset_2714;
        city->highest_population = yearly.highest_population;
    }
    pharaoh_population_update_workforce(context);
    for (int32_t index = 0; index < 9; ++index) {
        if (current_city(context)->population >= milestones[index] &&
            context->population_milestones[index] == 0) {
            *context->messages->ui->popup = 1;
            pharaoh_city_message_post(context->messages, MessagePopulationMilestone + index,
                0, 0, NULL, 0);
            context->population_milestones[index] = 1;
        }
    }
}
