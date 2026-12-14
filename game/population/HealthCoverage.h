#pragma once

#include <stddef.h>
#include <stdint.h>
#include "building/BuildingRecord.h"


/* Native 0x004E7E60 walks buildings 1..3999 of the pool 0x007999D8. */
void CityCultureUpdateHealthCoverage(
    const BuildingRecord *buildings, size_t buildingCount,
    int32_t *coverage76, int32_t *coverage78,
    int32_t *coverage6e, int32_t *coverage75);
