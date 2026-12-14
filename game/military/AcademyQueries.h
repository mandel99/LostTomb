#pragma once

#include "building/ModelTypes.h"
#include "building/TypeQueries.h"
#include "military/ArmyUpdate.h"

#include <stddef.h>
#include <stdint.h>
#include "military/FormationRecord.h"

/* Buildings 0x007999D8, models 0x00705EA4, formations 0x00BCB9C8; the last
 * candidate's distances go to 0x00D3B4FC/0x00D3B4F8. */
int32_t FindClosestAcademy(
    const BuildingRecord buildings[BuildingRecordCount],
    const BuildingModelRecord *models,
    const FormationRecord *formations, int32_t formationId,
    int32_t *distanceX, int32_t *distanceY);
uint8_t CityMilitaryTrainingBonus(
    const BuildingRecord *buildings, int32_t academyActive,
    int16_t specialEnabled, int32_t specialBuildingId);
