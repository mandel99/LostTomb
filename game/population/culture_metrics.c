#include "pharaoh/population/culture_metrics.h"
#include "pharaoh/population/migration.h"
#include "pharaoh/core/percentage_scale.h"

#include "pharaoh/scenario/player_record.h"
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
    CULTURE_BUILDING_LIMIT = 4000,
    CULTURE_BEER_RESOURCE = 15
};

static void culture_add(int32_t *v, int32_t d)
{
    *v = (int32_t)((uint32_t)*v + (uint32_t)d);
}

/* A venue's show day BYTE (+0xA7..+0xA9) counts a show; without one the
   venue adds its weight to the no-show total. */
static void culture_show(int32_t counts[2], const PharaohBuildingTypeRecord *b,
    int32_t day, int32_t weight)
{
    const uint8_t days = day == 0 ? b->runtime_value_a7 :
        day == 1 ? b->runtime_value_a8 : b->venue_show_days_a9;
    if (days != 0) culture_add(&counts[0], 1);
    else culture_add(&counts[1], weight);
}

/* Complete C translation of Pharaoh.exe 0x004550E0. */
void pharaoh_entertainment_calculate_culture(
    const PharaohEntertainmentCultureContext *c)
{
    PharaohScenarioPlayerRuntime *const p =
        (PharaohScenarioPlayerRuntime *)(void *)c->players + *c->current_player;
    const PharaohBuildingTypeRecord *const buildings =
        (const PharaohBuildingTypeRecord *)(const void *)c->buildings;
    int32_t (*const shows)[2] = p->venue_shows;
    int32_t zoo[2];
    int32_t houses = 0, id, most, population;

    p->average_entertainment = 0;
    memset(p->venue_shows, 0, sizeof p->venue_shows);
    p->festival_square_shows = 0;
    p->festival_square_no_shows = 0;
    p->entertainment_advice_mode = 0;
    p->average_religion = 0;
    p->average_education = 0;
    p->average_health = 0;
    for (id = 1; id < CULTURE_BUILDING_LIMIT; ++id) {
        const PharaohBuildingTypeRecord *const b = &buildings[id];
        if (b->state != 1 || b->house_size == 0) continue;
        ++houses;
        culture_add(&p->average_entertainment, b->house_entertainment);
        culture_add(&p->average_religion, b->house_god_count);
        culture_add(&p->average_education, (int8_t)b->house_education_level);
        culture_add(&p->average_health, (int8_t)b->house_health_level);
    }
    if (houses != 0) {
        p->average_entertainment /= houses;
        p->average_religion /= houses;
        p->average_education /= houses;
        p->average_health /= houses;
    }
    zoo[0] = p->festival_square_shows;
    zoo[1] = p->festival_square_no_shows;
    for (id = 1; id < CULTURE_BUILDING_LIMIT; ++id) {
        const PharaohBuildingTypeRecord *const b = &buildings[id];
        if (b->state != 1) continue;
        switch (b->building_type) {
        case BUILDING_BOOTH:
            culture_show(shows[0], b, 0, 1);
            break;
        case BUILDING_BANDSTAND:
            culture_show(shows[0], b, 0, 2);
            culture_show(shows[1], b, 1, 2);
            break;
        case BUILDING_PAVILION:
            culture_show(shows[0], b, 0, 3);
            culture_show(shows[1], b, 1, 3);
            culture_show(shows[2], b, 2, 3);
            break;
        case BUILDING_SENET_HOUSE:
            culture_show(shows[3], b, 0, 100);
            break;
        case BUILDING_ZOO:
            culture_show(zoo, b, 0, 100);
            break;
        default:
            break;
        }
    }
    p->festival_square_shows = zoo[0];
    p->festival_square_no_shows = zoo[1];
    most = 0;
    if (shows[0][1] > most) {
        most = shows[0][1];
        p->entertainment_advice_mode = VENUE_JUGGLERS;
    }
    if (shows[1][1] > most) {
        most = shows[1][1];
        p->entertainment_advice_mode = VENUE_MUSICIANS;
    }
    if (shows[2][1] > most) {
        most = shows[2][1];
        p->entertainment_advice_mode = VENUE_DANCERS;
    }
    if (shows[3][1] > most) {
        most = shows[3][1];
        p->entertainment_advice_mode = VENUE_SENET;
    }
    if (zoo[1] > most)
        p->entertainment_advice_mode = VENUE_ZOO;
    population = p->population;
    p->festival_small_cost = population / 20 + 10;
    p->festival_large_cost = population / 10 + 20;
    p->festival_grand_cost = population / 5 + 40;
    p->festival_grand_beer = (int32_t)((uint32_t)(population / 500 + 1) * 100u);
    p->festival_grand_unavailable = 0;
    if ((int32_t)p->resources_stored[CULTURE_BEER_RESOURCE] < p->festival_grand_beer) {
        p->festival_grand_unavailable = 1;
        if (p->festival_size_choice == FESTIVAL_GRAND)
            p->festival_size_choice = FESTIVAL_LARGE;
    }
}
