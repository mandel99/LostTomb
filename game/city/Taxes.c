#include "city/Taxes.h"
#include "core/PercentageAdjust.h"

#include <stddef.h>
#include <string.h>
#include "building/BuildingStateIds.h"

_Static_assert(sizeof(HouseTaxMetric)==88 &&
    sizeof(TaxWeightedBand)==8,"native tax field strides");
_Static_assert(sizeof(BuildingTypeRecord)==264 &&
    offsetof(BuildingTypeRecord,houseSize)==5 &&
    offsetof(BuildingTypeRecord,subtype)==0x12 &&
    offsetof(BuildingTypeRecord,housePopulation)==0x1c &&
    offsetof(BuildingTypeRecord,taxCollectorService)==0x4e &&
    offsetof(BuildingTypeRecord,houseTaxIncome)==0x8c,
    "native house tax fields");

static int32_t SignedDword(uint32_t bits)
{
    return bits<=INT32_MAX?(int32_t)bits:
        (int32_t)((int64_t)bits-INT64_C(0x100000000));
}
static uint32_t AdjustTax(const CityTaxContext *c,uint32_t weighted)
{
    const int32_t taxed=AdjustByPercentage(
        SignedDword(weighted),*c->taxRate);
    return (uint32_t)AdjustByPercentage(taxed,
        c->difficultyScales[*c->difficulty]);
}
static int32_t BonusPresent(const BuildingTypeRecord *house)
{ return ((const uint8_t *)house)[0x88]!=0; }
static void AddHistory(BuildingTypeRecord *house,uint32_t value)
{
    house->houseTaxIncome=(int32_t)((uint32_t)house->houseTaxIncome+value);
}

PercentageScaleStatus CityTaxesCollectMonth(
    const CityTaxContext *c)
{
    c->populationCollected[0]=0;
    c->populationCollected[1]=0;
    c->populationUncollected[0]=0;
    c->populationUncollected[1]=0;
    for(int32_t i=0;i<2;++i){
        c->weighted[i].uncollected=0;
        c->weighted[i].collected=0;
    }
    for(int32_t i=0;i<20;++i) c->tierPopulation[i]=0;
    for(uint32_t id=1;SignedDword(id)<=*c->highestBuildingId;++id){
        BuildingTypeRecord *const house=&c->buildings[id];
        if(house->state!=BuildingStateInUse || house->houseSize==0) continue;
        const int32_t tier=house->subtype;
        const int32_t band=tier>=14;
        uint32_t metric=c->metrics[tier].metric;
        if(BonusPresent(house)) metric=(uint32_t)AdjustByPercentage(
            SignedDword(metric),110);
        const int32_t reloadedTier=house->subtype;
        const uint32_t population=(uint32_t)(int32_t)house->housePopulation;
        c->tierPopulation[reloadedTier]+=population;
        const uint32_t weighted=population*metric;
        if(house->taxCollectorService!=0){
            c->populationCollected[band]+=population;
            const uint32_t history=
                (uint32_t)c->difficultyScales[*c->difficulty]*
                (uint32_t)*c->taxRate*weighted;
            AddHistory(house,history);
            c->weighted[band].collected+=weighted;
        }else{
            c->populationUncollected[band]+=population;
            c->weighted[band].uncollected+=weighted;
        }
    }
    uint32_t income=AdjustTax(c,c->weighted[1].collected);
    c->yearCollected[1]+=income;
    const uint32_t plebs=AdjustTax(c,c->weighted[0].collected);
    income+=plebs;
    c->yearCollected[0]+=plebs;
    c->yearUncollected[1]+=AdjustTax(c,c->weighted[1].uncollected);
    c->yearUncollected[0]+=AdjustTax(c,c->weighted[0].uncollected);
    *c->treasury+=income;

    uint32_t numerator=c->populationCollected[0];
    uint32_t denominator=c->populationUncollected[0]+numerator;
    PercentageScaleResult rate=ScaleValueToPercent(
        SignedDword(numerator),SignedDword(denominator));
    if(rate.status!=PercentageScaleValue) return rate.status;
    c->coverage[0]=(uint32_t)rate.value;
    numerator=c->populationCollected[1];
    denominator=c->populationUncollected[1]+numerator;
    rate=ScaleValueToPercent(
        SignedDword(numerator),SignedDword(denominator));
    if(rate.status!=PercentageScaleValue) return rate.status;
    c->coverage[1]=(uint32_t)rate.value;
    denominator=c->populationUncollected[1]+c->populationUncollected[0];
    numerator=c->populationCollected[0];
    const uint32_t nobles=c->populationCollected[1];
    denominator+=numerator;
    numerator+=nobles;
    denominator+=nobles;
    rate=ScaleValueToPercent(
        SignedDword(numerator),SignedDword(denominator));
    if(rate.status!=PercentageScaleValue) return rate.status;
    c->coverage[2]=(uint32_t)rate.value;
    return PercentageScaleValue;
}

void CityTaxesEstimate(const CityTaxContext *c)
{
    const int32_t limit=*c->highestBuildingId;
    c->weighted[0].collected=0;
    c->weighted[1].collected=0;
    if(limit>=1) for(int32_t index=0;index<limit;++index){
        const BuildingTypeRecord *const house=&c->buildings[index+1];
        if(house->state!=BuildingStateInUse || house->houseSize==0) continue;
        const int32_t tier=house->subtype;
        const uint32_t metric=c->metrics[tier].metric;
        if(house->taxCollectorService!=0)
            c->weighted[tier>=14].collected+=
                (uint32_t)(int32_t)house->housePopulation*metric;
    }
    const uint32_t nobles=AdjustTax(c,c->weighted[1].collected);
    const uint32_t plebs=AdjustTax(c,c->weighted[0].collected);
    const uint32_t collected=c->yearCollected[0]+c->yearCollected[1];
    const uint32_t remainingMonths=UINT32_C(12)-*c->month;
    *c->taxesThisYear=collected;
    *c->forecast=(nobles+plebs)*remainingMonths+collected;
}
