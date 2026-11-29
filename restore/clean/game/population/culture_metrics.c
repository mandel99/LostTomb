#include "pharaoh/population/culture_metrics.h"
#include "pharaoh/core/percentage_scale.h"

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
    PharaohPopulationYearlyState *state)
{
    int32_t age;
    state->yearly_reset_2714 = 0;
    state->previous_population = state->population;
    state->population = 0;
    for (age = 0; age < 100; ++age)
        state->population += state->age_counts[age];
    if (state->highest_population < state->population)
        state->highest_population = state->population;
    state->yearly_reset_26e4 = 0;
    state->cumulative_population += state->population;
    ++state->years_counted;
    state->average_population =
        state->cumulative_population / state->years_counted;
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

/* Complete C translation of Pharaoh.exe 0x004550E0. */
void pharaoh_entertainment_calculate_culture(PharaohCultureMetrics *metrics,
    const PharaohCultureBuilding *buildings, size_t building_count)
{
    size_t building_id;
    int32_t houses = 0;
    int32_t maximum_demand = 0;

    metrics->average_entertainment = 0;
    metrics->juggler_shows = 0;
    metrics->juggler_no_shows_weighted = 0;
    metrics->musician_shows = 0;
    metrics->musician_no_shows_weighted = 0;
    metrics->dancer_shows = 0;
    metrics->dancer_no_shows_weighted = 0;
    metrics->senet_shows = 0;
    metrics->senet_no_shows_weighted = 0;
    metrics->zoo_shows = 0;
    metrics->zoo_no_shows_weighted = 0;
    metrics->venue_needing_shows = VENUE_NONE;
    metrics->average_religion = 0;
    metrics->average_education = 0;
    metrics->average_health = 0;

    for (building_id = 1; building_id < building_count; ++building_id) {
        const PharaohCultureBuilding *building = &buildings[building_id];
        if (building->state != 1u || building->house_size == 0u) continue;
        ++houses;
        metrics->average_entertainment += building->entertainment;
        metrics->average_religion += building->religion;
        metrics->average_education += building->education;
        metrics->average_health += building->health;
    }
    if (houses != 0) {
        metrics->average_entertainment /= houses;
        metrics->average_religion /= houses;
        metrics->average_education /= houses;
        metrics->average_health /= houses;
    }

    for (building_id = 1; building_id < building_count; ++building_id) {
        const PharaohCultureBuilding *building = &buildings[building_id];
        if (building->state != 1u) continue;
        if (building->type == BUILDING_BOOTH) {
            if (building->show_days_left[0] != 0) ++metrics->juggler_shows;
            else ++metrics->juggler_no_shows_weighted;
        } else if (building->type == BUILDING_BANDSTAND) {
            if (building->show_days_left[0] != 0) ++metrics->juggler_shows;
            else metrics->juggler_no_shows_weighted += 2;
            if (building->show_days_left[1] != 0) ++metrics->musician_shows;
            else metrics->musician_no_shows_weighted += 2;
        } else if (building->type == BUILDING_PAVILION) {
            if (building->show_days_left[0] != 0) ++metrics->juggler_shows;
            else metrics->juggler_no_shows_weighted += 3;
            if (building->show_days_left[1] != 0) ++metrics->musician_shows;
            else metrics->musician_no_shows_weighted += 3;
            if (building->show_days_left[2] != 0) ++metrics->dancer_shows;
            else metrics->dancer_no_shows_weighted += 3;
        } else if (building->type == BUILDING_SENET_HOUSE) {
            if (building->show_days_left[0] != 0) ++metrics->senet_shows;
            else metrics->senet_no_shows_weighted += 100;
        } else if (building->type == BUILDING_ZOO) {
            if (building->show_days_left[0] != 0) ++metrics->zoo_shows;
            else metrics->zoo_no_shows_weighted += 100;
        }
    }

    if (metrics->juggler_no_shows_weighted > 0) {
        metrics->venue_needing_shows = VENUE_JUGGLERS;
        maximum_demand = metrics->juggler_no_shows_weighted;
    }
    if (metrics->musician_no_shows_weighted > maximum_demand) {
        metrics->venue_needing_shows = VENUE_MUSICIANS;
        maximum_demand = metrics->musician_no_shows_weighted;
    }
    if (metrics->dancer_no_shows_weighted > maximum_demand) {
        metrics->venue_needing_shows = VENUE_DANCERS;
        maximum_demand = metrics->dancer_no_shows_weighted;
    }
    if (metrics->senet_no_shows_weighted > maximum_demand) {
        metrics->venue_needing_shows = VENUE_SENET;
        maximum_demand = metrics->senet_no_shows_weighted;
    }
    if (metrics->zoo_no_shows_weighted > maximum_demand)
        metrics->venue_needing_shows = VENUE_ZOO;

    metrics->festival_cost[0] = metrics->population / 20 + 10;
    metrics->festival_cost[1] = metrics->population / 10 + 20;
    metrics->festival_cost[2] = metrics->population / 5 + 40;
    metrics->festival_grand_beer = (metrics->population / 500 + 1) * 100;
    metrics->festival_not_enough_beer = 0;
    if (metrics->stored_beer < metrics->festival_grand_beer) {
        metrics->festival_not_enough_beer = 1;
        if (metrics->festival_selected_size == FESTIVAL_GRAND)
            metrics->festival_selected_size = FESTIVAL_LARGE;
    }
}
