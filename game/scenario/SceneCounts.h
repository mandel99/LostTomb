#pragma once

#include "map/RoadNetwork.h"
#include "map/RoadAccess.h"
#include "building/OccupancyQuery.h"
#include "simulation/IndustryQueries.h"

typedef struct CityBuildingCounts {
    uint32_t total[237], active[237];
    uint32_t servicesTotal[36], servicesActive[36];
} CityBuildingCounts;

typedef struct SceneCounts {
    SavedGameInitializeContext *initialize;
    RoadNetworkContext *roads;
    RoadAccessContext *access;
    ScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    const WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const int32_t *highestBuilding; /* 0x0078D790 */
    uint32_t *totalBuildings; /* 0x00705AF0, 237 building kinds */
    uint32_t *activeBuildings; /* 0x0070573C, 237 building kinds */
    uint32_t *serviceTotals; /* 0x0078D6DC, 36 service slots */
    uint32_t *serviceActives; /* 0x0078D64C, 36 service slots */
    OccupancyState *occupancy;
    IndustryQueryContext farmQuery;
} SceneCounts;

void CityRebuildBuildingCounts(SceneCounts *c);
void SavedGameBindCountSteps(
    SavedGameInitializeOperations *ops, SceneCounts *c);
