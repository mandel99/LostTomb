#ifndef PHARAOH_SIMULATION_DISEASE_H
#define PHARAOH_SIMULATION_DISEASE_H

#include <stdint.h>

#include "pharaoh/building/type_queries.h"

int32_t pharaoh_city_health_find_plague_house(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t highest_id);
void pharaoh_city_health_change(int32_t *health, int32_t amount);

#endif
