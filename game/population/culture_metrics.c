#include "pharaoh/population/culture_metrics.h"
#include "pharaoh/population/migration.h"
#include "pharaoh/core/percentage_scale.h"

#include <string.h>

_Static_assert(sizeof(PharaohHealthCoverageBuilding) == 0x108 &&
    offsetof(PharaohHealthCoverageBuilding, population) == 0x1c &&
    offsetof(PharaohHealthCoverageBuilding, coverage_6e) == 0x6e &&
    offsetof(PharaohHealthCoverageBuilding, coverage_75) == 0x75 &&
    offsetof(PharaohHealthCoverageBuilding, coverage_76) == 0x76 &&
    offsetof(PharaohHealthCoverageBuilding, coverage_78) == 0x78,
    "native health coverage building layout");

/* Complete one-callee C translation of Pharaoh.exe 0x004E8630. */
void pharaoh_city_population_request_yearly_update(
    int32_t *player_one_update_flag,
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t highest_building_id,
    PharaohHousePopulationPlayerMetrics *current_player)
{
    *player_one_update_flag = 1;
    (void)pharaoh_house_population_calculate_types(
        buildings, highest_building_id, current_player);
}

/* Complete C translation of Pharaoh.exe 0x004E7E60. */


void pharaoh_population_rebuild_yearly_totals(
    PharaohMigrationCity *cities, int32_t player)
{
    PharaohMigrationCity *const city = &cities[player];
    int32_t age;
    city->yearly_update_requested = 0;
    city->previous_population = city->population;
    city->population = 0;
    for (age = 0; age < 100; ++age)
        city->population += city->people_at_age[age];
    if (city->highest_population < city->population)
        city->highest_population = city->population;
    city->yearly_reset_26e4 = 0;
    city->cumulative_population += city->population;
    ++city->years_counted;
    city->average_population =
        city->cumulative_population / city->years_counted;
}

enum {
    BUILDING_BANDSTAND = 0x1e,
    BUILDING_BOOTH = 0x1f,
    BUILDING_SENET_HOUSE = 0x20,
    BUILDING_PAVILION = 0x21,
    BUILDING_ZOO = 0xe2,
    VENUE_NONE = 0,
    VENUE_JUGGLERS = 1,
    VENUE_MUSICIANS = 2,
    VENUE_DANCERS = 3,
    VENUE_SENET = 4,
    VENUE_ZOO = 5,
    FESTIVAL_LARGE = 2,
    FESTIVAL_GRAND = 3
};

enum {
    CULTURE_BUILDING_STRIDE = 0x108,
    CULTURE_BUILDING_LIMIT = 4000,
    CULTURE_PLAYER_STRIDE = 0x49d8,
    CULTURE_POPULATION = 0x24,
    CULTURE_JUGGLER_SHOWS = 0x4360, CULTURE_JUGGLER_NO_SHOWS = 0x4364,
    CULTURE_MUSICIAN_SHOWS = 0x4368, CULTURE_MUSICIAN_NO_SHOWS = 0x436c,
    CULTURE_DANCER_SHOWS = 0x4370, CULTURE_DANCER_NO_SHOWS = 0x4374,
    CULTURE_SENET_SHOWS = 0x4378, CULTURE_SENET_NO_SHOWS = 0x437c,
    CULTURE_VENUE_NEEDING_SHOWS = 0x4380, CULTURE_AVERAGE_ENTERTAINMENT = 0x4384,
    CULTURE_ZOO_SHOWS = 0x44c8, CULTURE_ZOO_NO_SHOWS = 0x44cc,
    CULTURE_FESTIVAL_SELECTED_SIZE = 0x44f4,
    CULTURE_FESTIVAL_COST = 0x4504, CULTURE_FESTIVAL_GRAND_BEER = 0x4510,
    CULTURE_FESTIVAL_NOT_ENOUGH_BEER = 0x4514,
    CULTURE_AVERAGE_RELIGION = 0x4518, CULTURE_AVERAGE_EDUCATION = 0x451c,
    CULTURE_AVERAGE_HEALTH = 0x4520, CULTURE_STORED_BEER = 0x492c
};

static int32_t culture_get(const uint8_t *p, size_t o)
{
    int32_t v;
    memcpy(&v, p + o, sizeof v);
    return v;
}

static void culture_put(uint8_t *p, size_t o, int32_t v)
{
    memcpy(p + o, &v, sizeof v);
}

static void culture_add(uint8_t *p, size_t o, int32_t v)
{
    culture_put(p, o, (int32_t)((uint32_t)culture_get(p, o) + (uint32_t)v));
}

/* A venue's show day BYTE (+0xA7..+0xA9) counts a show; without one the
   venue adds its weight to the no-show total. */
static void culture_show(uint8_t *p, const uint8_t *b, size_t day,
    size_t shows, int32_t weight)
{
    if (b[0xa7 + day] != 0) culture_add(p, shows, 1);
    else culture_add(p, shows + 4, weight);
}

/* Complete C translation of Pharaoh.exe 0x004550E0. */
void pharaoh_entertainment_calculate_culture(
    const PharaohEntertainmentCultureContext *c)
{
    static const uint16_t cleared[] = {
        CULTURE_AVERAGE_ENTERTAINMENT, CULTURE_JUGGLER_SHOWS,
        CULTURE_JUGGLER_NO_SHOWS, CULTURE_MUSICIAN_SHOWS,
        CULTURE_MUSICIAN_NO_SHOWS, CULTURE_DANCER_SHOWS,
        CULTURE_DANCER_NO_SHOWS, CULTURE_SENET_SHOWS, CULTURE_SENET_NO_SHOWS,
        CULTURE_ZOO_SHOWS, CULTURE_ZOO_NO_SHOWS, CULTURE_VENUE_NEEDING_SHOWS,
        CULTURE_AVERAGE_RELIGION, CULTURE_AVERAGE_EDUCATION,
        CULTURE_AVERAGE_HEALTH
    };
    uint8_t *const p = c->players + *c->current_player * CULTURE_PLAYER_STRIDE;
    int32_t houses = 0, id, most, population;
    size_t k;

    for (k = 0; k < sizeof cleared / sizeof cleared[0]; ++k)
        culture_put(p, cleared[k], 0);
    for (id = 1; id < CULTURE_BUILDING_LIMIT; ++id) {
        const uint8_t *const b = c->buildings + id * CULTURE_BUILDING_STRIDE;
        if (b[0] != 1 || b[5] == 0) continue;
        ++houses;
        culture_add(p, CULTURE_AVERAGE_ENTERTAINMENT, (int8_t)b[0x80]);
        culture_add(p, CULTURE_AVERAGE_RELIGION, (int8_t)b[0x83]);
        culture_add(p, CULTURE_AVERAGE_EDUCATION, (int8_t)b[0x81]);
        culture_add(p, CULTURE_AVERAGE_HEALTH, (int8_t)b[0x82]);
    }
    if (houses != 0) {
        culture_put(p, CULTURE_AVERAGE_ENTERTAINMENT,
            culture_get(p, CULTURE_AVERAGE_ENTERTAINMENT) / houses);
        culture_put(p, CULTURE_AVERAGE_RELIGION,
            culture_get(p, CULTURE_AVERAGE_RELIGION) / houses);
        culture_put(p, CULTURE_AVERAGE_EDUCATION,
            culture_get(p, CULTURE_AVERAGE_EDUCATION) / houses);
        culture_put(p, CULTURE_AVERAGE_HEALTH,
            culture_get(p, CULTURE_AVERAGE_HEALTH) / houses);
    }
    for (id = 1; id < CULTURE_BUILDING_LIMIT; ++id) {
        const uint8_t *const b = c->buildings + id * CULTURE_BUILDING_STRIDE;
        int16_t type;
        if (b[0] != 1) continue;
        memcpy(&type, b + 0x10, sizeof type);
        switch (type) {
        case BUILDING_BOOTH:
            culture_show(p, b, 0, CULTURE_JUGGLER_SHOWS, 1);
            break;
        case BUILDING_BANDSTAND:
            culture_show(p, b, 0, CULTURE_JUGGLER_SHOWS, 2);
            culture_show(p, b, 1, CULTURE_MUSICIAN_SHOWS, 2);
            break;
        case BUILDING_PAVILION:
            culture_show(p, b, 0, CULTURE_JUGGLER_SHOWS, 3);
            culture_show(p, b, 1, CULTURE_MUSICIAN_SHOWS, 3);
            culture_show(p, b, 2, CULTURE_DANCER_SHOWS, 3);
            break;
        case BUILDING_SENET_HOUSE:
            culture_show(p, b, 0, CULTURE_SENET_SHOWS, 100);
            break;
        case BUILDING_ZOO:
            culture_show(p, b, 0, CULTURE_ZOO_SHOWS, 100);
            break;
        default:
            break;
        }
    }
    most = 0;
    if (culture_get(p, CULTURE_JUGGLER_NO_SHOWS) > most) {
        most = culture_get(p, CULTURE_JUGGLER_NO_SHOWS);
        culture_put(p, CULTURE_VENUE_NEEDING_SHOWS, VENUE_JUGGLERS);
    }
    if (culture_get(p, CULTURE_MUSICIAN_NO_SHOWS) > most) {
        most = culture_get(p, CULTURE_MUSICIAN_NO_SHOWS);
        culture_put(p, CULTURE_VENUE_NEEDING_SHOWS, VENUE_MUSICIANS);
    }
    if (culture_get(p, CULTURE_DANCER_NO_SHOWS) > most) {
        most = culture_get(p, CULTURE_DANCER_NO_SHOWS);
        culture_put(p, CULTURE_VENUE_NEEDING_SHOWS, VENUE_DANCERS);
    }
    if (culture_get(p, CULTURE_SENET_NO_SHOWS) > most) {
        most = culture_get(p, CULTURE_SENET_NO_SHOWS);
        culture_put(p, CULTURE_VENUE_NEEDING_SHOWS, VENUE_SENET);
    }
    if (culture_get(p, CULTURE_ZOO_NO_SHOWS) > most)
        culture_put(p, CULTURE_VENUE_NEEDING_SHOWS, VENUE_ZOO);
    population = culture_get(p, CULTURE_POPULATION);
    culture_put(p, CULTURE_FESTIVAL_COST, population / 20 + 10);
    culture_put(p, CULTURE_FESTIVAL_COST + 4, population / 10 + 20);
    culture_put(p, CULTURE_FESTIVAL_COST + 8, population / 5 + 40);
    culture_put(p, CULTURE_FESTIVAL_GRAND_BEER,
        (int32_t)((uint32_t)(population / 500 + 1) * 100u));
    culture_put(p, CULTURE_FESTIVAL_NOT_ENOUGH_BEER, 0);
    if (culture_get(p, CULTURE_STORED_BEER) <
            culture_get(p, CULTURE_FESTIVAL_GRAND_BEER)) {
        culture_put(p, CULTURE_FESTIVAL_NOT_ENOUGH_BEER, 1);
        if (culture_get(p, CULTURE_FESTIVAL_SELECTED_SIZE) == FESTIVAL_GRAND)
            culture_put(p, CULTURE_FESTIVAL_SELECTED_SIZE, FESTIVAL_LARGE);
    }
}
