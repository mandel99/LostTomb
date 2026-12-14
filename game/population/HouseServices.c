#include "population/HouseServices.h"

#include <string.h>

#include "building/TypeQueries.h"
#include "building/BuildingStateIds.h"
#include "religion/GodIds.h"

enum { CultureGodsCount = 5 };

/* The native decay order of the access BYTEs. */
static BuildingTypeRecord *CultureHouse(const HouseCultureContext *c, int32_t id)
{
    BuildingTypeRecord *const b = (BuildingTypeRecord *)(void *)c->buildings + id;
    return b->state == BuildingStateInUse && b->houseSize != 0 ? b : NULL;
}

/* Complete C translation of Pharaoh.exe 0x00454E20. */
void HouseDecayCulture(const HouseCultureContext *c)
{
    int32_t id;
    size_t k;
    for (id = 1; id <= *c->highestBuilding; ++id) {
        BuildingTypeRecord *const b = CultureHouse(c, id);
        if (b == NULL) continue;
        uint8_t *const cells[] = {
            &b->houseBoothAccess, &b->houseBandstandAccess, &b->housePavilionAccess,
            &b->houseSenetAccess, &b->houseZooAccess, &b->houseCourthouseAccess,
            &b->houseSchoolAccess, &b->houseLibraryAccess, &b->houseDentistAccess,
            &b->houseApothecaryAccess, &b->housePhysicianAccess, &b->houseWaterService,
            &b->houseMortuaryAccess, &b->houseGodAccess[0], &b->houseGodAccess[1],
            &b->houseGodAccess[2], &b->houseGodAccess[3], &b->houseGodAccess[4] };
        for (k = 0; k < sizeof cells / sizeof cells[0]; ++k) {
            uint8_t *const v = cells[k];
            *v = *v > 1 ? (uint8_t)(*v - 1) : 0;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x00454FA0: the base entertainment
   is the average venue coverage over five, as a signed BYTE. */
void HouseCalculateCulture(const HouseCultureContext *c)
{
    int32_t id, god;
    for (id = 1; id <= *c->highestBuilding; ++id) {
        BuildingTypeRecord *const b = CultureHouse(c, id);
        uint32_t sum;
        int8_t entertainment;
        if (b == NULL) continue;
        sum = (uint32_t)c->venueCoverage[0] + (uint32_t)c->venueCoverage[1] +
            (uint32_t)c->venueCoverage[2] + (uint32_t)c->venueCoverage[3] +
            (uint32_t)c->venueCoverage[4];
        b->houseEducationLevel = 0;
        b->houseHealthLevel = 0;
        b->houseGodCount = 0;
        entertainment = (int8_t)(uint8_t)(((int32_t)sum / 5) / 5);
        if (b->houseBoothAccess != 0) entertainment = (int8_t)(uint8_t)(entertainment + 10);
        if (b->houseBandstandAccess != 0) entertainment = (int8_t)(uint8_t)(entertainment + 20);
        if (b->housePavilionAccess != 0) entertainment = (int8_t)(uint8_t)(entertainment + 30);
        if (b->houseSenetAccess != 0) entertainment = (int8_t)(uint8_t)(entertainment + 40);
        if (b->houseZooAccess != 0)
            entertainment = entertainment > 60 ? (int8_t)100
                : (int8_t)(uint8_t)(entertainment + 40);
        if (entertainment > 100) entertainment = 100;
        b->houseEntertainment = (uint8_t)entertainment;
        if (b->houseSchoolAccess != 0 || b->houseLibraryAccess != 0)
            b->houseEducationLevel =
                b->houseSchoolAccess != 0 && b->houseLibraryAccess != 0 ? 2 : 1;
        for (god = Osiris; god < CultureGodsCount; ++god)
            if (b->houseGodAccess[god] != 0) ++b->houseGodCount;
        if (b->housePhysicianAccess != 0) ++b->houseHealthLevel;
        if (b->houseMortuaryAccess != 0) ++b->houseHealthLevel;
    }
}

/* Complete C translation of Pharaoh.exe 0x004539E0. */
void BuildingsUpdateDesirability(
    const BuildingDesirabilityContext *c)
{
    int32_t id;
    for (id = 1; id <= *c->highestBuilding; ++id) {
        BuildingTypeRecord *const b = (BuildingTypeRecord *)(void *)c->buildings + id;
        int32_t gridOffset, size;
        uint8_t level;
        if (b->state != BuildingStateInUse) continue;
        gridOffset = b->gridOffset;
        size = b->size;
        if (size == 1) {
            b->houseDesirability = (int8_t)(uint8_t)c->desirability[gridOffset];
        } else {
            int32_t value = -9999, row, col;
            for (row = 0; row < size; ++row)
                for (col = 0; col < size; ++col) {
                    const int32_t candidate = c->desirability[
                        (uint32_t)gridOffset + c->footprints[row][col].gridOffset];
                    if (candidate > value) value = candidate;
                }
            b->houseDesirability = (int8_t)(uint8_t)value;
        }
        if (b->hasWaterNearby != 0) b->houseDesirability = (int8_t)(uint8_t)(b->houseDesirabilityByte + 10);
        level = c->elevation[gridOffset];
        if (level == 1) b->houseDesirability = (int8_t)(uint8_t)(b->houseDesirabilityByte + 10);
        else if (level == 2) b->houseDesirability = (int8_t)(uint8_t)(b->houseDesirabilityByte + 12);
        else if (level == 3) b->houseDesirability = (int8_t)(uint8_t)(b->houseDesirabilityByte + 14);
        else if (level == 4) b->houseDesirability = (int8_t)(uint8_t)(b->houseDesirabilityByte + 16);
        else if (level >= 5) b->houseDesirability = (int8_t)(uint8_t)(b->houseDesirabilityByte + 18);
    }
}
