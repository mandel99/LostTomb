#include "population/HealthCoverage.h"
#include "core/PercentageScale.h"
#include "building/BuildingStateIds.h"
#include "building/BuildingRecord.h"


/* Unchanged complete C owner004E7E60, moved from CultureMetrics.c. */
void CityCultureUpdateHealthCoverage(
    const BuildingRecord *buildings, size_t buildingCount,
    int32_t *apothecaryCoverage, int32_t *mortuaryCoverage,
    int32_t *physicianCoverage, int32_t *dentistCoverage)
{
    int32_t population = 0;
    int32_t apothecaryCovered = 0;
    int32_t mortuaryCovered = 0;
    int32_t physicianCovered = 0;
    int32_t dentistCovered = 0;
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
        if (building->houseApothecaryAccess != 0u) apothecaryCovered += housePopulation;
        if (building->houseMortuaryAccess != 0u) mortuaryCovered += housePopulation;
        if (building->houseDentistAccess != 0u) dentistCovered += housePopulation;
        if (building->housePhysicianAccess != 0u) physicianCovered += housePopulation;
    }
    *apothecaryCoverage = ScaleValueToPercent(apothecaryCovered, population).value;
    *mortuaryCoverage = ScaleValueToPercent(mortuaryCovered, population).value;
    *dentistCoverage = ScaleValueToPercent(dentistCovered, population).value;
    *physicianCoverage = ScaleValueToPercent(physicianCovered, population).value;
}
