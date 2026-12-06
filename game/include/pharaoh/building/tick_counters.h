#ifndef PHARAOH_BUILDING_TICK_COUNTERS_H
#define PHARAOH_BUILDING_TICK_COUNTERS_H

#include <stdint.h>
#include "pharaoh/core/crt_random.h"

typedef struct PharaohBuildingTick47Counters {
    uint32_t counter_c8;
    uint32_t counter_cc;
    uint32_t counter_dc;
    uint32_t counter_e0;
} PharaohBuildingTick47Counters;

void pharaoh_building_reset_tick47_counters(
    PharaohBuildingTick47Counters *counters);
void pharaoh_building_maintenance_update_fire_direction(
    PharaohCrtRandom *random, uint32_t *fire_spread_direction);

#endif
