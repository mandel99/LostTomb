#pragma once

#include <stdint.h>

#include "building/TypeQueries.h"

enum {
    FinanceShareRows = 3,
    FinanceShareBuildingTypes = 5
};

typedef struct FinanceMoneyShareRow {
    int32_t buildingTypeCount;
    int32_t buildingTypes[FinanceShareBuildingTypes];
    int32_t weight;
} FinanceMoneyShareRow;

_Static_assert(sizeof(FinanceMoneyShareRow) == 0x1c,
    "native finance share row");

int32_t CityFinanceMoneyShare(int32_t money,uint32_t index,
    const FinanceMoneyShareRow table[FinanceShareRows],
    const int32_t *buildingCountTotal);

int32_t CityFinanceBuildingMoneyValue(
    const BuildingTypeRecord *buildings,int32_t buildingId,
    int32_t personalSavings,int32_t treasury,
    const FinanceMoneyShareRow mansionShares[FinanceShareRows],
    const FinanceMoneyShareRow palaceShares[FinanceShareRows],
    const int32_t *buildingCountTotal);
