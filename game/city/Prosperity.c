#include "city/Prosperity.h"
#include "building/BuildingTypeIds.h"

#include <stddef.h>
#include <string.h>
#include "building/BuildingStateIds.h"

_Static_assert(BuildingRecordCount==4000 &&
    sizeof(BuildingTypeRecord)==264 &&
    offsetof(BuildingTypeRecord,gridOffset)==0xc &&
    offsetof(BuildingTypeRecord,buildingType)==0x10 &&
    offsetof(PyramidTilePlacement,missingTile)==12,
    "native completed-monument fields");

static int32_t SignedDword(uint32_t bits)
{
    return bits<=INT32_MAX?(int32_t)bits:
        (int32_t)((int64_t)bits-INT64_C(0x100000000));
}
static int32_t AddDword(int32_t a,int32_t b)
{ return SignedDword((uint32_t)a+(uint32_t)b); }
static int32_t SubtractDword(int32_t a,int32_t b)
{ return SignedDword((uint32_t)a-(uint32_t)b); }

int32_t CityTempleComplexWageBonus(
    const TempleWageBonusContext *c)
{
    if(*c->templeCount==0) return 0;
    if(BuildingGroupIndex(c->buildings,*c->templeBuilding)!=1)
        return 0;
    return TempleUpgradePresent(c->buildings,
        *c->templeBuilding,2)?-2:0;
}

uint8_t CityHasCompletedMonument(
    const CompletedMonumentContext *c)
{
    MapSurfaceContext *const surface=c->surface;
    for(int32_t id=1;id<BuildingRecordCount;++id){
        const BuildingTypeRecord *const building=&surface->buildings[id];
        if(building->state!=BuildingStateInUse) continue;
        if(building->buildingType==Pyramid){
            if(building->monumentRemainingBlocks>=1) continue;
            const uint8_t variant=building->pyramidSizeVariant;
            const int32_t relative=SignedDword(
                (uint32_t)c->pyramidAnchorOffsets[variant]+
                (uint32_t)building->gridOffset-(uint32_t)surface->map->origin);
            PyramidMapSegmentUpdate(surface,
                relative%228,relative/228,3,0);
            if(surface->pyramidPlacement->missingTile==0) return 1;
        }else if(building->buildingType==Sphinx && *c->sphinxStage>=16)
            return 1;
    }
    return 0;
}

PercentageScaleStatus CityRatingsProsperityExplanation(
    const ProsperityExplanationContext *c)
{
    const int32_t bonus=CityTempleComplexWageBonus(c->temple);
    int32_t income=*c->income[0],expense=*c->expense[0];
    for(int32_t i=1;i<4;++i) income=AddDword(income,*c->income[i]);
    for(int32_t i=1;i<5;++i) expense=AddDword(expense,*c->expense[i]);
    const int32_t net=SubtractDword(income,expense);
    const int32_t extra=*c->constructionThisYear;
    int32_t score=0,priority=0,reason=4;
    if(net>0) score=5;
    else if(AddDword(SubtractDword(extra/2,expense),income)>0) score=3;
    else if(net<0){priority=8;score=-8;}
    else if(AddDword(SubtractDword(extra,expense),income)<0){
        priority=5;score=-5;
    }
    const int32_t value=*c->supplyLevel;
    if(value>=0 && value<=1) --score;
    const int32_t first=*c->income[3],second=*c->expense[4];
    if(first>second) ++score;
    else if(first<second){
        if(priority<1){priority=1;reason=11;}
        --score;
    }else if(priority==0){priority=1;reason=11;}

    if(*c->unfilled>0){
        if(priority<1){priority=1;reason=10;}
        --score;
    }else{
        const int32_t unemployment=*c->unemployment;
        if(unemployment<5) score+=2;
        else if(unemployment<10){
            if(priority==0){priority=1;reason=5;}
        }else if(unemployment<15){
            --score;
            if(priority<1){priority=1;reason=5;}
        }else if(unemployment<20){
            score-=2;
            if(priority<2){priority=2;reason=5;}
        }else{
            score-=3;
            if(priority<3){priority=3;reason=5;}
        }
    }
    const int32_t gap=SubtractDword(SubtractDword(
        *c->wageUnitsLastYear/12,*c->kingdomWage),bonus);
    if(gap>5) score+=2;
    else if(gap>0) ++score;
    else if(gap<-10){
        if(priority<3){priority=3;reason=6;}
        score-=3;
    }else if(gap<-5){
        score-=2;
        if(priority<2){priority=2;reason=6;}
    }else if(gap<0){
        --score;
        if(priority<1){priority=1;reason=6;}
    }
    const PercentageScaleResult low=ScaleValueToPercent(
        *c->poorHousingPopulation,*c->population);
    if(low.status!=PercentageScaleValue) return low.status;
    const PercentageScaleResult high=ScaleValueToPercent(
        *c->fineHousingPopulation,*c->population);
    if(high.status!=PercentageScaleValue) return high.status;
    if(low.value>95){
        if(priority<1){priority=1;reason=7;}
        --score;
    }
    if(high.value>10) score+=2;
    if(*c->tributeUnpaid!=0){
        --score;
        if(priority<1){priority=1;reason=8;}
    }
    if(*c->senetHouseShows>0) ++score;
    if(CityHasCompletedMonument(c->monuments)!=0) ++score;

    const int32_t current=*c->prosperity;
    const int32_t next=AddDword(current,score);
    if(score==0 || (current<=0 && *c->currentYear==*c->scenarioStartYear)){
        *c->explanation=0;
        *c->trend=2;
    }else if(score<=0){
        *c->trend=1;
        *c->explanation=reason;
    }else{
        *c->trend=0;
        const int32_t cap=*c->cap;
        if(next<=cap) *c->explanation=priority>0?reason:0;
        else{
            const int32_t reloaded=*c->prosperity;
            if(reloaded>cap) *c->trend=1;
            else *c->trend=reloaded>=cap?2:0;
            *c->explanation=3;
        }
    }
    return PercentageScaleValue;
}
