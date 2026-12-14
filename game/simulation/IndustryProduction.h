#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "building/TypeQueries.h"

enum {
    IndustryInputNone = 0,
    IndustryTypeBrickworks = 204,
    IndustryInputLoad = 100,
    IndustryStrawLoad = 25,
    IndustryProgressPerInput = 200
};

int32_t IndustryHasProducedResource(
    const BuildingTypeRecord *buildings, int32_t buildingId);
void IndustryStartNewProduction(
    BuildingTypeRecord *buildings, int32_t buildingId);
/* Buildings 0x007999D8, image grid 0x00B7482C, crop base 0x00F565DC. */
void NativeCropsAdvance(BuildingTypeRecord *buildings,
    int32_t buildingId, int32_t *imageGrid, int32_t cropImageBase);
void IndustryUpdateMonthSchedule(uint8_t schedule[10],
    const int32_t months[10][4], uint32_t currentMonth,
    uint32_t alternateMode);
