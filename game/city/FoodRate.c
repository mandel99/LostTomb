#include "city/FoodRate.h"

int32_t CityFoodConsumptionRate(const FoodRateContext *c)
{
    const TempleWageBonusContext *city=c->requestedCity;
    if(*city->templeCount!=0 &&
        BuildingGroupIndex(city->buildings,*city->templeBuilding)==4)
        return 20;
    city=c->selectedCity;
    if(*city->templeCount!=0 &&
        BuildingGroupIndex(city->buildings,*city->templeBuilding)==0 &&
        TempleUpgradePresent(city->buildings,*city->templeBuilding,1))
        return 20;
    return 25;
}
