#pragma once
#include "population/FoodSupplyQuery.h"
#include "ui/CityUndoLive.h"
typedef struct FarmGrowthContext {
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *maxProgress; /* 0x00BCA34C */
    const FoodSupplyQueryContext *food;
    const FarmTileDrawContext *draw;
} FarmGrowthContext;
uint8_t FarmGrow(const FarmGrowthContext *,int32_t building); /* 0x00488350 */
