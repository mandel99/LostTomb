#include "monuments/ObeliskQueries.h"
#include "building/BuildingTypeIds.h"
#include "building/BuildingStateIds.h"

int32_t ObeliskFirstUnfinished(
    const BuildingTypeRecord *buildings,
    const ScenarioPlayerRuntime *players, const int32_t *currentPlayer)
{
    const int32_t player = *currentPlayer;
    int32_t result = 0;
    for (int32_t slot = 0; slot < 3; ++slot) {
        if (result != 0) return result;
        const int32_t id = players[player].monumentBuildingIds[slot];
        if (id != 0 && buildings[id].state == BuildingStateInUse &&
            (buildings[id].buildingType == SmallObelisk ||
             buildings[id].buildingType == LargeObelisk) &&
            buildings[id].pyramidWorkPhase != 100)
            result = id;
    }
    return result;
}
