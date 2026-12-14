#pragma once

#include "building/TypeQueries.h"
#include "monuments/Definitions.h"
#include "scenario/ScenarioInitCustom.h"

extern uint32_t pyramidPartCounts[5];
extern uint32_t mastabaPartCounts[3];

typedef struct MonumentSlotContext {
    const BuildingTypeRecord *buildings;
    ScenarioPlayerRuntime *players;
    const int32_t *currentPlayer;
    const int16_t *goalDefinitionIds;
    const int32_t *highestBuilding;
    const int32_t *pyramidStyle;
    const uint32_t *pyramidParts, *mastabaParts;
} MonumentSlotContext;

int32_t MonumentDefinitionForBuilding(
    const MonumentSlotContext *c, int32_t buildingId);
void MonumentRebuildPlayerSlots(const MonumentSlotContext *c);
