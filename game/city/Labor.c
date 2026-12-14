#include "city/Labor.h"
#include "building/BuildingTypeIds.h"
#include "map/FerryRouting.h"
#include "core/PercentageAdjust.h"

#include <stddef.h>
#include <string.h>
#include "building/BuildingStateIds.h"

_Static_assert(sizeof(LaborCategory)==20 &&
    sizeof(LaborTypeCategory)==20 &&
    sizeof(LaborBuildingModel)==40 && sizeof(LaborWeight)==8,
    "native labor strides");
_Static_assert(sizeof(BuildingTypeRecord)==264 &&
    offsetof(BuildingTypeRecord,buildingType)==0x10 &&
    offsetof(BuildingTypeRecord,housesCovered)==0x18 &&
    offsetof(BuildingTypeRecord,laborShare)==0x1a &&
    offsetof(BuildingTypeRecord,resourceId)==0x43,
    "native labor building fields");

static int32_t SignedDword(uint32_t bits)
{
    return bits<=INT32_MAX?(int32_t)bits:
        (int32_t)((int64_t)bits-INT64_C(0x100000000));
}
static int32_t AddDword(int32_t a,int32_t b)
{ return SignedDword((uint32_t)a+(uint32_t)b); }
static int32_t SubtractDword(int32_t a,int32_t b)
{ return SignedDword((uint32_t)a-(uint32_t)b); }
static uint16_t BuildingFlag38(const BuildingTypeRecord *building)
{
    return (uint16_t)building->prevPartBuildingId;
}
static void StoreShare(BuildingTypeRecord *building,int32_t value)
{
    building->laborShare=(int16_t)(uint16_t)(uint32_t)value;
}

void CityLaborRebuildDemand(const CityLaborContext *c)
{
    for(int32_t i=0;i<10;++i){
        c->categories[i].buildingCount=0;
        c->categories[i].covered=0;
        c->categories[i].allocated=0;
        c->categories[i].demand=0;
    }
    for(uint32_t id=1;SignedDword(id)<=*c->highestBuildingId;++id){
        BuildingTypeRecord *const building=&c->buildings[id];
        if(building->state!=BuildingStateInUse) continue;
        int32_t group=c->typeCategories[building->buildingType].category;
        if(group==0 && (uint8_t)BuildingIsFloodplainFarm(
                c->industry,(int32_t)id)!=0) group=-1;
        ((uint8_t *)building)[0x42]=(uint8_t)(uint32_t)group;
        if(group<0) continue;
        if(group==3 && BuildingFlag38(building)!=0) continue;
        if((group==0 || group==1) && BuildingResourceIsPermitted(
                c->buildings,(int32_t)id,c->resourceFlags)!=0) continue;
        const int32_t covered=building->housesCovered;
        if(covered<=0) continue;
        LaborCategory *const category=&c->categories[group];
        category->demand=AddDword(category->demand,
            c->models[building->buildingType].workers);
        category->covered=AddDword(category->covered,covered);
        category->buildingCount=AddDword(category->buildingCount,1);
    }
}

PercentageScaleStatus CityLaborAllocateCategories(
    const CityLaborContext *c)
{
    for(int32_t i=0;i<10;++i) c->categories[i].allocated=0;
    int32_t total=0;
    for(int32_t i=0;i<10;++i) total=AddDword(total,c->categories[i].demand);
    *c->unfilled=0;
    int32_t left=*c->available;
    if(total>left){
        for(int32_t rank=1;rank<=9;++rank){
            for(int32_t i=0;i<9;++i){
                LaborCategory *const category=&c->categories[i];
                if(category->priority!=rank) continue;
                int32_t take=category->demand;
                if(take>left) take=left;
                category->allocated=take;
                left=SubtractDword(left,take);
                break;
            }
            if(left<=0) break;
        }
        uint32_t round=1;
        if(*c->available>1) while(left>0){
            for(int32_t i=0;i<9;++i){
                const LaborWeight *const weight=&c->weights[i];
                LaborCategory *const category=
                    &c->categories[weight->category];
                if(category->priority!=0) continue;
                const int32_t current=category->allocated;
                const int32_t space=SubtractDword(category->demand,current);
                if(space<=0) continue;
                int32_t take=weight->weight;
                if(take>left) take=left;
                if(take>space) take=space;
                left=SubtractDword(left,take);
                category->allocated=AddDword(current,take);
                if(left<=0) break;
            }
            if(left<=0) break;
            ++round;
            if(SignedDword(round)>=*c->available) break;
        }
        *c->employed=*c->available;
        for(int32_t i=0;i<9;++i)
            *c->unfilled=AddDword(*c->unfilled,SubtractDword(
                c->categories[i].demand,c->categories[i].allocated));
    }else{
        for(int32_t i=0;i<10;++i)
            c->categories[i].allocated=c->categories[i].demand;
        *c->employed=total;
    }
    *c->freeWorkers=SubtractDword(*c->available,*c->employed);
    const PercentageScaleResult percentage=ScaleValueToPercent(
        *c->freeWorkers,*c->available);
    if(percentage.status!=PercentageScaleValue)
        return percentage.status;
    *c->unemploymentRate=percentage.value;
    return PercentageScaleValue;
}

void CityLaborRebuildBuildingShares(const CityLaborContext *c)
{
    (void)ScaleValueToPercent(100,c->categories[8].buildingCount);
    for(uint32_t id=1;SignedDword(id)<=*c->highestBuildingId;++id){
        BuildingTypeRecord *const building=&c->buildings[id];
        if(building->state!=BuildingStateInUse) continue;
        const int32_t group=
            c->typeCategories[building->buildingType].category;
        if(group==0){
            if((uint8_t)BuildingIsFloodplainFarm(c->industry,
                    (int32_t)id)!=0) continue;
        }else if(group==3){
            if(BuildingFlag38(building)!=0) continue;
        }else if(group<0) continue;
        StoreShare(building,0);
        const int32_t denominator=c->categories[group].covered;
        const int32_t covered=building->housesCovered;
        if(covered!=0){
            /* Signed WORD*100*100 fits int32; this use cannot raise IDIV
               overflow. Zero denominator retains the native zero result. */
            const PercentageScaleResult share=
                ScaleValueToPercent(covered*100,denominator);
            StoreShare(building,share.value);
        }
    }
}

static void StoreWorkers(BuildingTypeRecord *building,int32_t value)
{
    const uint16_t bits=(uint16_t)(uint32_t)value;
    memcpy(&building->numWorkers,&bits,sizeof(bits));
}

void CityLaborAssignBuildings(const CityLaborContext *c,
    FerryContext *ferry)
{
    int32_t left[10];
    for(int32_t i=0;i<10;++i)
        left[i]=c->categories[i].allocated<c->categories[i].demand;
    int32_t bound=*c->highestBuildingId;
    if(bound>=1) for(int32_t id=1;;++id){
        BuildingTypeRecord *const b=&c->buildings[id];
        if(b->state!=BuildingStateInUse) goto nextFirst;
        const int32_t group=c->typeCategories[b->buildingType].category;
        if((group==0 || group==1) && (uint8_t)BuildingIsFloodplainFarm(c->industry,id)!=0)
            goto nextFirst;
        if(group<0 || (group==3 && BuildingFlag38(b)!=0)) goto nextFirst;
        StoreWorkers(b,0);
        if(group==0 || group==1){
            if(BuildingResourceIsPermitted(c->buildings,id,c->resourceFlags)!=0) goto nextFirst;
        }else if(group==2){
            const int32_t type=b->buildingType;
            if((type==Bandstand || type==Booth || type==Pavilion) && BuildingFlag38(b)!=0) goto nextFirst;
        }else if(group==8){
            const int32_t type=b->buildingType;
            if((type==Weaponsmith || type==ChariotMaker) && BuildingResourceIsPermitted(c->buildings,id,c->resourceFlags)!=0)
                goto nextFirst;
        }
        int16_t share=b->laborShare;
        if(share<=0) goto nextFirst;
        const int32_t cached=left[group];
        if(cached==0) StoreWorkers(b,c->models[b->buildingType].workers);
        else{
            int32_t amount=AdjustByPercentage(c->categories[group].allocated,share)/100;
            const int32_t maximum=c->models[b->buildingType].workers;
            if(amount>=maximum) amount=maximum;
            StoreWorkers(b,amount);
            left[group]=AddDword(cached,amount);
        }
nextFirst:
        bound=*c->highestBuildingId;if(id+1>bound) break;
    }
    for(int32_t i=0;i<10;++i) if(left[i]!=0) left[i]=SubtractDword(left[i],1);
    for(int32_t i=0;i<10;++i){
        const int32_t allocated=c->categories[i].allocated;
        left[i]=left[i]<allocated?SubtractDword(allocated,left[i]):0;
    }
    if(bound>=1) for(int32_t id=1;;++id){
        BuildingTypeRecord *const b=&c->buildings[id];
        if(b->state!=BuildingStateInUse) goto nextSecond;
        const int32_t group=c->typeCategories[b->buildingType].category;
        if(group==0){
            if((uint8_t)BuildingIsFloodplainFarm(c->industry,id)!=0) goto nextSecond;
        }else if(group<0 || group==8) goto nextSecond;
        else if(group==2 && BuildingFlag38(b)!=0) goto nextSecond;
        if((group==0 || group==1) && BuildingResourceIsPermitted(c->buildings,id,c->resourceFlags)!=0)
            goto nextSecond;
        int16_t share=b->laborShare;
        if(share<=0 || left[group]==0) goto nextSecond;
        const int32_t workers=b->numWorkers,maximum=c->models[b->buildingType].workers;
        if(workers>=maximum) goto nextSecond;
        const int32_t needed=SubtractDword(maximum,workers);
        if(needed>left[group]){
            StoreWorkers(b,AddDword(workers,left[group]));left[group]=0;
        }else{
            StoreWorkers(b,AddDword(workers,needed));left[group]=SubtractDword(left[group],needed);
        }
nextSecond:
        bound=*c->highestBuildingId;if(id+1>bound) break;
    }
    if(bound>=1) for(int32_t id=1;;++id){
        BuildingTypeRecord *const b=&c->buildings[id];
        if(b->state==BuildingStateInUse && b->buildingType==FerryLanding){
            if(b->numWorkers!=0 && c->buildings[b->linkedFerryBuildingId].numWorkers>0)
                FerryUpdateTiles(ferry,id,1,1);
            else{FerryUpdateTiles(ferry,id,1,3);FerryQueuesRelease(ferry,id);}
        }
        bound=*c->highestBuildingId;if(id+1>bound) break;
    }
}
