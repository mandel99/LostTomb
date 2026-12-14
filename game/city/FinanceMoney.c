#include "city/FinanceMoney.h"
#include "building/BuildingTypeIds.h"

#include "core/X87Numeric.h"
#include "building/BuildingStateIds.h"

int32_t CityFinanceMoneyShare(int32_t money,uint32_t index,
    const FinanceMoneyShareRow table[FinanceShareRows],
    const int32_t *buildingCountTotal)
{
    uint32_t buildings[FinanceShareRows];
    uint32_t total;
    int32_t rowIndex;

    if(money<1)return 0;
    for(rowIndex=0;rowIndex<FinanceShareRows;++rowIndex){
        const FinanceMoneyShareRow *row=&table[rowIndex];
        int32_t typeIndex;
        buildings[rowIndex]=0;
        for(typeIndex=0;typeIndex<row->buildingTypeCount;++typeIndex){
            buildings[rowIndex]+=(uint32_t)
                buildingCountTotal[row->buildingTypes[typeIndex]];
        }
    }
    total=(uint32_t)table[2].weight*buildings[2];
    total+=(uint32_t)table[1].weight*buildings[1];
    total+=(uint32_t)table[0].weight*buildings[0];
    if(total==0)return 0;
    return X87I32RatioMultiply(table[index].weight,
        (int32_t)total,money);
}
int32_t CityFinanceBuildingMoneyValue(
    const BuildingTypeRecord *buildings,int32_t buildingId,
    int32_t personalSavings,int32_t treasury,
    const FinanceMoneyShareRow mansionShares[FinanceShareRows],
    const FinanceMoneyShareRow palaceShares[FinanceShareRows],
    const int32_t *buildingCountTotal)
{
    const BuildingTypeRecord *building=&buildings[buildingId];
    if(building->state!=BuildingStateInUse)return 0;
    switch(building->buildingType){
    case PersonalMansion:
        return CityFinanceMoneyShare(personalSavings,0,
            mansionShares,buildingCountTotal);
    case FamilyMansion:
        return CityFinanceMoneyShare(personalSavings,1,
            mansionShares,buildingCountTotal);
    case DynastyMansion:
        return CityFinanceMoneyShare(personalSavings,2,
            mansionShares,buildingCountTotal);
    case VillagePalace: case TownPalace: case VillagePalaceUp: case TownPalaceUp: case CityPalace:
        return CityFinanceMoneyShare(treasury,2,
            palaceShares,buildingCountTotal);
    case TaxCollector: case TaxCollectorUp:
        return CityFinanceMoneyShare(treasury,0,
            palaceShares,buildingCountTotal);
    case Courthouse:
        return CityFinanceMoneyShare(treasury,1,
            palaceShares,buildingCountTotal);
    default:
        return 0;
    }
}

