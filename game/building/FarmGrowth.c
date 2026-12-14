#include "building/FarmGrowth.h"
_Static_assert(offsetof(BuildingTypeRecord,farmProgress)==0x54,"native farm progress");
/* 0x00488350: caller-visible result in AL only. */
uint8_t FarmGrow(const FarmGrowthContext *c,int32_t building)
{
    if(!(uint8_t)BuildingIsFarm(c->buildings,building)) return 0;
    BuildingTypeRecord *b=&c->buildings[building];
    uint8_t *delay=&b->industryCurseDays;
    if(*delay) { --*delay; return 1; }
    int32_t growth=FoodSupplyFarmCapacity(c->food,building,0);
    if(growth) {
        b->farmProgress=(int16_t)((uint16_t)b->farmProgress+(uint16_t)growth);
        if(b->farmProgress>*c->maxProgress) b->farmProgress=(int16_t)*c->maxProgress;
    }
    CityUndoPlaceFarm(c->draw,building,0);
    return 1;
}
