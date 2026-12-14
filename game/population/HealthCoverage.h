#pragma once

#include <stddef.h>
#include <stdint.h>
#include "building/BuildingRecord.h"


/* Native 0x004E7E60 walks buildings 1..3999 of the pool 0x007999D8. */
void CityCultureUpdateHealthCoverage(
    const BuildingRecord *buildings, size_t buildingCount,
    int32_t *apothecaryCoverage, int32_t *mortuaryCoverage,
    int32_t *physicianCoverage, int32_t *dentistCoverage);
