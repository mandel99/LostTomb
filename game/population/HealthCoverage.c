#include "population/HealthCoverage.h"
#include "core/PercentageScale.h"
#include "building/BuildingStateIds.h"
#include "building/BuildingRecord.h"


/* Unchanged complete C owner004E7E60, moved from CultureMetrics.c. */
void CityCultureUpdateHealthCoverage(
    const BuildingRecord *buildings, size_t buildingCount,
    int32_t *coverage76, int32_t *coverage78,
    int32_t *coverage6e, int32_t *coverage75)
{
    int32_t population = 0;
    int32_t covered76 = 0;
    int32_t covered78 = 0;
    int32_t covered6e = 0;
    int32_t covered75 = 0;
    size_t buildingId;

    for (buildingId = 1; buildingId < buildingCount; ++buildingId) {
        const BuildingRecord *building = &buildings[buildingId];
        int32_t housePopulation;
        if (building->state != BuildingStateInUse || building->houseSize == 0u ||
            building->housePopulation == 0) {
            continue;
        }
        housePopulation = building->housePopulation;
        population += housePopulation;
        if (building->houseApothecaryAccess != 0u) covered76 += housePopulation;
        if (building->houseMortuaryAccess != 0u) covered78 += housePopulation;
        if (building->houseDentistAccess != 0u) covered75 += housePopulation;
        if (building->housePhysicianAccess != 0u) covered6e += housePopulation;
    }
    *coverage76 = ScaleValueToPercent(covered76, population).value;
    *coverage78 = ScaleValueToPercent(covered78, population).value;
    *coverage75 = ScaleValueToPercent(covered75, population).value;
    *coverage6e = ScaleValueToPercent(covered6e, population).value;
}
