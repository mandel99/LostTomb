#ifndef PHARAOH_SCENARIO_SCENE_COUNTS_H
#define PHARAOH_SCENARIO_SCENE_COUNTS_H

#include "pharaoh/map/road_network.h"
#include "pharaoh/map/road_access.h"
#include "pharaoh/building/occupancy_query.h"
#include "pharaoh/simulation/industry_queries.h"

typedef struct PharaohCityBuildingCounts {
    uint32_t total[237], active[237];
    uint32_t services_total[36], services_active[36];
} PharaohCityBuildingCounts;

typedef struct PharaohSceneCounts {
    PharaohSavedGameInitializeContext *initialize;
    PharaohRoadNetworkContext *roads;
    PharaohRoadAccessContext *access;
    PharaohScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const int32_t *current_player; /* 0x00EAAC28 */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const int32_t *highest_building; /* 0x0078D790 */
    uint32_t *total_buildings; /* 0x00705AF0, 237 building kinds */
    uint32_t *active_buildings; /* 0x0070573C, 237 building kinds */
    uint32_t *service_totals; /* 0x0078D6DC, 36 service slots */
    uint32_t *service_actives; /* 0x0078D64C, 36 service slots */
    PharaohOccupancyState *occupancy;
    PharaohIndustryQueryContext farm_query;
} PharaohSceneCounts;

void pharaoh_city_rebuild_building_counts(PharaohSceneCounts *c);
void pharaoh_saved_game_bind_count_steps(
    PharaohSavedGameInitializeOperations *ops, PharaohSceneCounts *c);

#endif
