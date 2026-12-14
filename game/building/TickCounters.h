#pragma once

#include <stdint.h>
#include "core/CrtRandom.h"

typedef struct BuildingTick47Counters {
    uint32_t counterC8;
    uint32_t counterCc;
    uint32_t counterDc;
    uint32_t counterE0;
} BuildingTick47Counters;

void BuildingResetTick47Counters(
    BuildingTick47Counters *counters);
void BuildingMaintenanceUpdateFireDirection(
    CrtRandom *random, uint32_t *fireSpreadDirection);
