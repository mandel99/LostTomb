#include "pharaoh/building/farm_growth.h"
_Static_assert(offsetof(PharaohBuildingTypeRecord,farm_progress)==0x54,"native farm progress");
/* 0x00488350: caller-visible result in AL only. */
uint8_t pharaoh_farm_grow(const PharaohFarmGrowthContext *c,int32_t building)
{
    if(!(uint8_t)pharaoh_building_is_farm(c->buildings,building)) return 0;
    PharaohBuildingTypeRecord *b=&c->buildings[building];
    uint8_t *delay=&b->industry_curse_days;
    if(*delay) { --*delay; return 1; }
    int32_t growth=pharaoh_food_supply_farm_capacity(c->food,building,0);
    if(growth) {
        b->farm_progress=(int16_t)((uint16_t)b->farm_progress+(uint16_t)growth);
        if(b->farm_progress>*c->max_progress) b->farm_progress=(int16_t)*c->max_progress;
    }
    pharaoh_city_undo_place_farm(c->draw,building,0);
    return 1;
}
