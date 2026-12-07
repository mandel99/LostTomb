#ifndef PHARAOH_MILITARY_ACADEMY_QUERIES_H
#define PHARAOH_MILITARY_ACADEMY_QUERIES_H

#include "pharaoh/building/model_types.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/military/army_update.h"

#include <stddef.h>
#include <stdint.h>

/* Buildings 0x007999D8, models 0x00705EA4, formations 0x00BCB9C8; the last
 * candidate's distances go to 0x00D3B4FC/0x00D3B4F8. */
int32_t pharaoh_find_closest_academy(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    const PharaohBuildingModelRecord *models,
    const PharaohArmyFormation *formations, int32_t formation_id,
    int32_t *distance_x, int32_t *distance_y);
uint8_t pharaoh_city_military_training_bonus(
    const PharaohBuildingTypeRecord *buildings, int32_t academy_active,
    int16_t special_enabled, int32_t special_building_id);

#endif
