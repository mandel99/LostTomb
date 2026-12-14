#pragma once
#include "building/TypeQueries.h"
#include "map/TerrainQueries.h"
#include "runtime/RandomGenerator.h"
#include "scenario/ScenarioInitCustom.h"

typedef struct HouseHealthContext {
    BuildingTypeRecord *buildings;
    const HouseModel *houseModels; /* 0x0070CDCC */
    const ScenarioPlayerRuntime *players;
    const uint32_t *currentPlayer;
    const uint8_t *difficulty;             /* 0x00784CB0 */
    RandomGeneratorContext random;
    MapRingActorSearchContext search;
} HouseHealthContext;

void HouseUpdateHealth(HouseHealthContext *c,
    int32_t building,uint32_t recalculate); /*004E7F00*/
