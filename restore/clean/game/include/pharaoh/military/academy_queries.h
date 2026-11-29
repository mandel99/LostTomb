#ifndef PHARAOH_MILITARY_ACADEMY_QUERIES_H
#define PHARAOH_MILITARY_ACADEMY_QUERIES_H

#include "pharaoh/building/model_types.h"
#include "pharaoh/building/type_queries.h"

#include <stddef.h>
#include <stdint.h>

typedef struct PharaohAcademyQueryBuilding {
    uint8_t state;
    int16_t type;
    int16_t x;
    int16_t y;
    int16_t workers;
} PharaohAcademyQueryBuilding;

int32_t pharaoh_find_closest_academy(
    const PharaohAcademyQueryBuilding *buildings, size_t building_count,
    const PharaohBuildingModelRecord *models,
    const int16_t *formation_building_ids, int32_t formation_id);
uint8_t pharaoh_city_military_training_bonus(
    const PharaohBuildingTypeRecord *buildings, int32_t academy_active,
    int16_t special_enabled, int32_t special_building_id);

#endif
