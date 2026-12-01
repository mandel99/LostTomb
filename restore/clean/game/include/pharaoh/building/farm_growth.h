#ifndef PHARAOH_BUILDING_FARM_GROWTH_H
#define PHARAOH_BUILDING_FARM_GROWTH_H
#include "pharaoh/population/food_supply_query.h"
#include "pharaoh/ui/city_undo_live.h"
typedef struct PharaohFarmGrowthContext {
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *max_progress; /* 0x00BCA34C */
    const PharaohFoodSupplyQueryContext *food;
    const PharaohFarmTileDrawContext *draw;
} PharaohFarmGrowthContext;
uint8_t pharaoh_farm_grow(const PharaohFarmGrowthContext *,int32_t building); /* 0x00488350 */
#endif
