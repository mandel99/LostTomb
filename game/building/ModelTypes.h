#pragma once

#include <stddef.h>
#include <stdint.h>

enum {
    BuildingModelRecordCount = 237,
    HouseModelRecordCount = 20,
    BuildingModelFieldCount = 10,
    HouseModelFieldCount = 22
};

typedef struct BuildingModelRecord {
    int32_t cost;
    int32_t desirabilityValue;
    int32_t desirabilityStep;
    int32_t desirabilityStepSize;
    int32_t desirabilityRange;
    int32_t laborers;
    int32_t fireRiskIncrement;
    int32_t damageRiskIncrement;
    int32_t walkerCost;
    int32_t serviceReduction;
} BuildingModelRecord;

typedef struct HouseModel {
    int32_t devolveDesirability;
    int32_t evolveDesirability;
    int32_t entertainment;
    int32_t water;
    int32_t religion;
    int32_t education;
    int32_t market;
    int32_t dentist;
    int32_t courthouse;
    int32_t health;
    int32_t foodTypes;
    int32_t pottery;
    int32_t linen;
    int32_t jewelry;
    int32_t beer;
    int32_t crimeGrowth;
    int32_t crimeBase;
    int32_t prosperity;
    int32_t maxPeople;
    int32_t taxMultiplier;
    int32_t malariaRisk;
    int32_t diseaseRisk;
} HouseModel;

typedef BuildingModelRecord BuildingModelTable[
    BuildingModelRecordCount];
typedef HouseModel HouseModelTable[HouseModelRecordCount];

_Static_assert(sizeof(BuildingModelRecord) == 0x28,
    "native building model row has ten 32-bit fields");
_Static_assert(offsetof(BuildingModelRecord, serviceReduction) == 0x24,
    "native building model field order");
_Static_assert(sizeof(HouseModel) == 0x58,
    "native house model row has twenty-two 32-bit fields");
_Static_assert(offsetof(HouseModel, diseaseRisk) == 0x54,
    "native house model field order");
