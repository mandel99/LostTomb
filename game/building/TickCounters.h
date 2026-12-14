#pragma once

#include <stdint.h>
#include "core/CrtRandom.h"

typedef struct BuildingMaintenanceCounters {
    uint32_t first;
    uint32_t second;
    uint32_t third;
    uint32_t fourth;
} BuildingMaintenanceCounters;

void BuildingResetMaintenanceCounters(
    BuildingMaintenanceCounters *counters);
void BuildingMaintenanceUpdateFireDirection(
    CrtRandom *random, uint32_t *fireSpreadDirection);
