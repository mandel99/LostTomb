#include "city/FoodSupply.h"
#include "building/BuildingTypeIds.h"
#include "map/TerrainQueries.h"
#include "core/PercentageScale.h"
#include "core/PercentageAdjust.h"
#include <stddef.h>
#include "building/BuildingStateIds.h"

_Static_assert(sizeof(BuildingTypeRecord)==264 &&
    offsetof(BuildingTypeRecord,houseSize)==5 &&
    offsetof(BuildingTypeRecord,housePopulation)==28 &&
    offsetof(BuildingTypeRecord,numWorkers)==64 &&
    offsetof(BuildingTypeRecord,hasRoadAccess)==68 &&
    offsetof(BuildingTypeRecord,houseFood54)==84 &&
    offsetof(BuildingTypeRecord,granaryFood56)==86 &&
    sizeof(BuildingModelRecord)==40 &&
    offsetof(BuildingModelRecord,laborers)==20,
    "native food storage overlays");

static int32_t SignedTotal(uint32_t value)
{
    return value<=INT32_MAX?(int32_t)value:
        (int32_t)((int64_t)value-INT64_C(0x100000000));
}

void CityRebuildFood(const CityFoodContext *c)
{
    uint32_t houseFood[9]={0},stored62=0,stored66=0;
    for(int32_t i=0;i<9;++i) c->stocks[i]=0;
    const int32_t initialCount=*c->buildingCount;
    *c->totalStored=0;*c->availableTypes=0;
    *c->months=0;*c->staffedGranaries=0;
    *c->under100=0;*c->under50=0;*c->under50WithFood=0;
    if(initialCount>=1) for(int32_t id=1;;++id){
        BuildingTypeRecord *const b=&c->buildings[id];
        if(b->state==BuildingStateInUse){
            if(b->buildingType==Granary || b->buildingType==GranaryUp){
                b->hasRoadAccess=0;
                if(MapHasRoadAccessGranary(c->road,b->x,b->y)){
                    b->hasRoadAccess=1;
                    /* Signed WORD workers*100 is in[-3276800,3276700];
                       the native IDIV overflow case is impossible here. */
                    const int32_t coverage=ScaleValueToPercent(
                        b->numWorkers,c->models[b->buildingType].laborers).value;
                    if(coverage<100) ++*c->under100;
                    if(coverage<50){
                        uint32_t total=0;
                        for(int32_t i=1;i<=8;++i)
                            total+=(uint32_t)(int32_t)b->granaryFood56[i];
                        ++*c->under50;
                        if(SignedTotal(total)>0) ++*c->under50WithFood;
                    }else{
                        stored62+=(uint32_t)(int32_t)b->granaryFood56[6];
                        stored66+=(uint32_t)(int32_t)b->granaryFood56[8];
                        for(int32_t i=0;i<9;++i)
                            c->stocks[i]+=(uint32_t)(int32_t)b->granaryFood56[i];
                        ++*c->staffedGranaries;
                        const TutorialCompletionContext *const t=c->tutorial;
                        if(*t->advisorOverride==0){
                            if(*t->missionId==t->rules[2].missionThreshold &&
                                t->flags[2]==0 && t->flags[1]!=0 &&
                                SignedTotal(stored66)>=400){
                                TutorialSetFlag(t,2);
                                if(*t->advisorOverride!=0) goto nextFood;
                            }
                            if(*t->missionId==t->rules[7].missionThreshold &&
                                t->flags[7]==0 && SignedTotal(stored62)>=800)
                                TutorialSetFlag(t,7);
                        }
                    }
                }
            }else if(b->houseSize!=0 && b->housePopulation!=0){
                for(int32_t i=0;i<8;++i)
                    houseFood[i+1]+=(uint32_t)(int32_t)b->houseFood54[i];
            }
        }
nextFood:
        if(id+1>*c->buildingCount) break;
    }
    for(int32_t i=1;i<=8;++i) if(c->stocks[i]!=0 || houseFood[i]!=0){
        *c->totalStored+=c->stocks[i];
        ++*c->availableTypes;
    }
    const int32_t rate=CityFoodConsumptionRate(c->rate);
    const int32_t need=AdjustByPercentage(*c->population,rate);
    *c->monthlyNeed=need;
    if(need<=0) *c->months=SignedTotal(*c->totalStored)>0;
    else *c->months=(uint32_t)(SignedTotal(*c->totalStored)/need);
    if(*c->editorActive!=0){*c->availableTypes=1;*c->months=12;}
}

void CityUpdateFood(const CityFoodUpdateContext *c)
{
    if(*c->enabled!=0) CityRebuildFood(c->playerOne);
    const int32_t count=*c->buildingCount;
    if(count<1) return;
    const uint32_t editor=*c->editorActive;
    for(int32_t id=1;id<=count;++id){
        BuildingTypeRecord *const b=&c->buildings[id];
        if(b->state==BuildingStateInUse && (b->buildingType==Bazaar || b->buildingType==BazaarUp) &&
            editor!=0) b->granaryFood56[0]=200;
    }
}
