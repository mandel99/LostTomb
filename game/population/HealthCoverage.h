#pragma once

#include <stddef.h>
#include <stdint.h>

typedef struct HealthCoverageBuilding {
    uint8_t state;
    uint8_t reserved[4];
    uint8_t houseSize;
    uint8_t reserved2[0x16];
    int16_t population;
    uint8_t reserved3[0x50];
    uint8_t coverage6e;
    uint8_t reserved4[6];
    uint8_t coverage75;
    uint8_t coverage76;
    uint8_t reserved5;
    uint8_t coverage78;
    uint8_t reserved6[0x8f];
} HealthCoverageBuilding;

/* Native 0x004E7E60 walks buildings 1..3999 of the pool 0x007999D8. */
void CityCultureUpdateHealthCoverage(
    const HealthCoverageBuilding *buildings, size_t buildingCount,
    int32_t *coverage76, int32_t *coverage78,
    int32_t *coverage6e, int32_t *coverage75);
