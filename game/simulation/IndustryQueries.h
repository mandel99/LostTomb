#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "building/TypeQueries.h"

typedef bool (*BuildingPredicate)(void *userData, int32_t buildingId);
typedef void (*RawProducerDrawFunction)(void *userData, int32_t help,
    int32_t resource, int32_t languageGroup, int32_t showsStock);

typedef struct IndustryQueryContext {
    int32_t currentMonth;      /* 0x0078D7C0 */
    int32_t floodSeasonMonth; /* 0x00D386D0 */
    const int32_t *farmHarvestMonths; /* 0x0056F5B8, four months per crop */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    BuildingPredicate isFarm; /* 0x00488030 */
    BuildingPredicate isOnFloodplain; /* 0x004894A0 */
    void *userData;
} IndustryQueryContext;

/* 0x00508E00 draws the quarry panel with help 95 (stored at 0x00EADD54). */
typedef struct QuarryDrawContext {
    int32_t quarryHelp;
    RawProducerDrawFunction drawRawProducer;
    void *userData;
} QuarryDrawContext;

int32_t FarmNextHarvestMonth(
    const IndustryQueryContext *context, int32_t buildingId);
int32_t BuildingIsFloodplainFarm(
    const IndustryQueryContext *context, int32_t buildingId);
void DrawQuarry(
    const QuarryDrawContext *context, int32_t resource);
