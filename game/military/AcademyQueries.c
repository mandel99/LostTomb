#include "religion/GodIds.h"
#include "military/AcademyQueries.h"

#include "building/TypeQueries.h"
#include "building/BuildingStateIds.h"
#include "building/BuildingTypeIds.h"
#include "military/FormationRecord.h"

static int32_t Absolute(int32_t value) { return value < 0 ? -value : value; }

enum {
    AcademyNoDistance = 10000
};

/* Complete C translation of Pharaoh.exe 0x004B75C0. */
int32_t FindClosestAcademy(
    const BuildingRecord buildings[BuildingRecordCount],
    const BuildingModelRecord *models,
    const FormationRecord *formations, int32_t formationId,
    int32_t *distanceX, int32_t *distanceY)
{
    const BuildingRecord *fort =
        &buildings[formations[formationId].buildingId];
    int32_t bestId = 0;
    int32_t bestDistance = AcademyNoDistance;
    for (int32_t buildingId = 1; buildingId < BuildingRecordCount;
         ++buildingId) {
        const BuildingRecord *building = &buildings[buildingId];
        const int16_t type = building->buildingType;
        if (building->state != BuildingStateInUse ||
            (type != MilitaryAcademy && type != MilitaryAcademy2 &&
             type != MilitaryAcademy3) ||
            (int32_t)building->numWorkers < models[type].laborers) continue;
        const int32_t dx = Absolute((int32_t)fort->x - building->x);
        const int32_t dy = Absolute((int32_t)fort->y - building->y);
        *distanceX = dx;
        *distanceY = dy;
        const int32_t distance = dx >= dy ? dx : dy;
        if (distance < bestDistance) {
            bestDistance = distance;
            bestId = buildingId;
        }
    }
    return bestId;
}

/* Complete logical-byte C translation of Pharaoh.exe 0x004C4160. */
uint8_t CityMilitaryTrainingBonus(
    const BuildingRecord *buildings, int32_t academyActive,
    int16_t specialEnabled, int32_t specialBuildingId)
{
    const uint32_t academyBonus = academyActive != 0 ? 25u : 0u;
    if (specialEnabled != 0 &&
        BuildingGroupIndex(buildings, specialBuildingId) == Seth) {
        return (uint8_t)(academyBonus + 10u);
    }
    return (uint8_t)academyBonus;
}
