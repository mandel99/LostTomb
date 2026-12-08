#ifndef PHARAOH_POPULATION_CULTURE_METRICS_H
#define PHARAOH_POPULATION_CULTURE_METRICS_H

#include <stddef.h>
#include <stdint.h>
#include "pharaoh/building/type_queries.h"
#include "pharaoh/population/health_coverage.h"

struct PharaohMigrationCity;

/* Native 0x004E87A0 (player): rebuilds the player's yearly population
   totals in the shared city bank. */
void pharaoh_population_rebuild_yearly_totals(
    struct PharaohMigrationCity *cities, int32_t player);
void pharaoh_city_population_request_yearly_update(
    int32_t *player_one_update_flag,
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t highest_building_id,
    PharaohHousePopulationPlayerMetrics *current_player);


/* The current player's culture DWORDs: averages +0x4384/+0x4518..+0x4520,
   venue shows +0x4360..+0x437C and +0x44C8/+0x44CC, the venue needing
   shows +0x4380 and the festival costs +0x4504..+0x4514. */
typedef struct PharaohEntertainmentCultureContext {
    const uint8_t *buildings;        /* 0x007999D8, stride 0x108 */
    uint8_t *players;                /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;  /* 0x00EAAC28 */
} PharaohEntertainmentCultureContext;

/* Native 0x004550E0. */
void pharaoh_entertainment_calculate_culture(
    const PharaohEntertainmentCultureContext *c);

#endif
