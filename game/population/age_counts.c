#include "pharaoh/population/age_counts.h"
#include "pharaoh/population/displaced.h"

enum { PHARAOH_CENSUS_SCHOOL_AGE_END = 14 };

int32_t pharaoh_population_count_school_age(
    const int16_t people_at_age[PHARAOH_CENSUS_ACADEMY_AGE_END])
{
    int32_t age;
    int32_t count = 0;

    for (age = 0; age < PHARAOH_CENSUS_SCHOOL_AGE_END; ++age) {
        count += people_at_age[age];
    }
    return count;
}

int32_t pharaoh_population_count_academy_age(
    const int16_t people_at_age[PHARAOH_CENSUS_ACADEMY_AGE_END])
{
    int32_t age;
    int32_t count = 0;

    for (age = PHARAOH_CENSUS_SCHOOL_AGE_END;
         age < PHARAOH_CENSUS_ACADEMY_AGE_END;
         ++age) {
        count += people_at_age[age];
    }
    return count;
}

/* Complete C translation of Pharaoh.exe 0x004E8610. */
void pharaoh_population_clear_player2_capacity(uint8_t player_in_use,
    int32_t *total_capacity, int32_t *room_in_houses)
{
    if (player_in_use != 0u) {
        *total_capacity = 0;
        *room_in_houses = 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x004E92C0. */
int32_t pharaoh_population_age_group(
    const int16_t *people_at_age, int32_t group)
{
    int32_t age, count = 0;
    people_at_age += group * 10;
    for (age = 0; age < 10; ++age) count += people_at_age[age];
    return count;
}

/* Complete one-callee C translation of Pharaoh.exe 0x004E9460. */
int32_t pharaoh_population_working_age(const int16_t *people_at_age)
{
    return pharaoh_population_age_group(people_at_age, 2) +
        pharaoh_population_age_group(people_at_age, 3) +
        pharaoh_population_age_group(people_at_age, 4);
}

/* Complete C translation of Pharaoh.exe 0x004E9350. */
void pharaoh_population_remove_from_census(
    int16_t people_at_age[PHARAOH_CENSUS_AGE_COUNT], int32_t people,
    const uint32_t random_pool[PHARAOH_CENSUS_AGE_COUNT],
    int32_t random_pool_index)
{
    int32_t cursor = random_pool_index;
    int32_t misses = 0;
    uint32_t remaining = (uint32_t)people;
    while (remaining != 0u && misses < PHARAOH_CENSUS_AGE_COUNT) {
        const int32_t age = (int32_t)(random_pool[cursor] & 0x3fu);
        if (people_at_age[age] > 0) {
            --people_at_age[age];
            --remaining;
            misses = 0;
        } else {
            ++misses;
        }
        if (++cursor >= PHARAOH_CENSUS_AGE_COUNT) cursor = 0;
    }
    cursor = 10;
    misses = 0;
    while (remaining != 0u && misses < PHARAOH_CENSUS_AGE_COUNT) {
        if (people_at_age[cursor] > 0) {
            --people_at_age[cursor];
            --remaining;
            misses = 0;
        } else {
            ++misses;
        }
        if (++cursor >= PHARAOH_CENSUS_AGE_COUNT) cursor = 0;
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x004E9250. */
void pharaoh_city_population_remove_homeless(
    const PharaohDisplacedPopulationContext *context, int32_t player,
    int32_t people)
{
    PharaohDisplacedPopulationCity *const city = &context->cities[player];
    int32_t age;
    city->displaced_population = (int32_t)(
        (uint32_t)city->displaced_population + (uint32_t)people);
    pharaoh_population_remove_from_census(city->people_at_age, people,
        context->random_pool, *context->random_pool_index);
    city->population = 0;
    for (age = 0; age < PHARAOH_CENSUS_AGE_COUNT; ++age) {
        city->population = (int32_t)((uint32_t)city->population +
            (uint32_t)(int32_t)city->people_at_age[age]);
    }
    if (city->highest_population < city->population)
        city->highest_population = city->population;
}

/* Complete C translation of Pharaoh.exe 0x004E9400. */
void pharaoh_population_add_to_census(
    int16_t people_at_age[PHARAOH_CENSUS_AGE_COUNT], int32_t people,
    const uint32_t random_pool[PHARAOH_CENSUS_AGE_COUNT],
    int32_t random_pool_index)
{
    int32_t cursor = random_pool_index;
    int32_t alternate = 0;
    uint32_t remaining = (uint32_t)people;
    while (remaining != 0u) {
        uint32_t age = random_pool[cursor] & 0x3fu;
        if (age > 50u) age -= 30u;
        else if (age < 10u && alternate != 0) age += 20u;
        people_at_age[age] =
            (int16_t)((uint16_t)people_at_age[age] + 1u);
        if (++cursor >= PHARAOH_CENSUS_AGE_COUNT) cursor = 0;
        alternate = !alternate;
        --remaining;
    }
}

/* Complete C translation of Pharaoh.exe 0x004E9700. */
void pharaoh_population_history_record_month(
    PharaohPopulationHistory *history, int32_t population)
{
    history->values[history->write_index] = population;
    if (++history->write_index >= PHARAOH_POPULATION_HISTORY_COUNT)
        history->write_index = 0;
    history->recorded_count =
        (int32_t)((uint32_t)history->recorded_count + 1u);
}

/* Complete full-EAX C translation of Pharaoh.exe 0x004E9760. */
int32_t pharaoh_population_history_at_month(
    const PharaohPopulationHistory *history, int32_t months_back,
    int32_t offset)
{
    int32_t index;
    if (months_back < history->recorded_count) {
        index = history->write_index - months_back;
        if (index < 0) index += PHARAOH_POPULATION_HISTORY_COUNT;
    } else {
        index = 0;
    }
    index += offset;
    if (index >= PHARAOH_POPULATION_HISTORY_COUNT)
        index -= PHARAOH_POPULATION_HISTORY_COUNT;
    return history->values[index];
}

/* Complete C translation of Pharaoh.exe 0x00527AD0. */
void pharaoh_population_graph_scale(
    int32_t maximum, int32_t *scale, int32_t *right_shift)
{
    static const int32_t scales[10] = {
        100, 200, 400, 800, 1600, 3200, 6400, 12800, 25600, 51200
    };
    static const int32_t limits[9] = {
        101, 201, 401, 801, 1601, 3201, 6401, 12801, 25601
    };
    int32_t index = 0;
    while (index < 9 && maximum >= limits[index]) ++index;
    *scale = scales[index];
    *right_shift = index - 1;
}
