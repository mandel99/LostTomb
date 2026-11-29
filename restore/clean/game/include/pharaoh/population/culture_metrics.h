#ifndef PHARAOH_POPULATION_CULTURE_METRICS_H
#define PHARAOH_POPULATION_CULTURE_METRICS_H

#include <stddef.h>
#include <stdint.h>
#include "pharaoh/building/type_queries.h"
#include "pharaoh/population/health_coverage.h"

typedef struct PharaohPopulationYearlyState {
    int32_t population;
    int32_t previous_population;
    int16_t age_counts[100];
    int32_t yearly_reset_26e4;
    int32_t average_population;
    int32_t cumulative_population;
    int32_t years_counted;
    int32_t yearly_reset_2714;
    int32_t highest_population;
} PharaohPopulationYearlyState;



void pharaoh_population_rebuild_yearly_totals(
    PharaohPopulationYearlyState *state);
void pharaoh_city_population_request_yearly_update(
    int32_t *player_one_update_flag,
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t highest_building_id,
    PharaohHousePopulationPlayerMetrics *current_player);


typedef struct PharaohCultureBuilding {
    uint8_t state;
    int16_t type;
    uint8_t house_size;
    int8_t entertainment;
    int8_t religion;
    int8_t education;
    int8_t health;
    uint8_t show_days_left[3];
} PharaohCultureBuilding;

typedef struct PharaohCultureMetrics {
    int32_t average_entertainment;
    int32_t juggler_shows;
    int32_t juggler_no_shows_weighted;
    int32_t musician_shows;
    int32_t musician_no_shows_weighted;
    int32_t dancer_shows;
    int32_t dancer_no_shows_weighted;
    int32_t senet_shows;
    int32_t senet_no_shows_weighted;
    int32_t zoo_shows;
    int32_t zoo_no_shows_weighted;
    int32_t venue_needing_shows;
    int32_t average_religion;
    int32_t average_education;
    int32_t average_health;
    int32_t population;
    int32_t festival_cost[3];
    int32_t festival_grand_beer;
    int32_t festival_not_enough_beer;
    int32_t festival_selected_size;
    int32_t stored_beer;
} PharaohCultureMetrics;

void pharaoh_entertainment_calculate_culture(PharaohCultureMetrics *metrics,
    const PharaohCultureBuilding *buildings, size_t building_count);

#endif
