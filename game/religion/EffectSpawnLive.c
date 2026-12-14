#include "religion/EffectSpawnLive.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerTypeIds.h"
static uint32_t Step(uint32_t x){return (x>>1)|((((x>>4)^x)&1u)<<30);}
void EffectSpawnLive(const EffectSpawnLiveState *c,int32_t selector)
{
    *c->effectSelector=selector;int32_t count=0,last=*c->highestBuildingId;
    for(int32_t i=1;i<=last;i++){
        if(c->eligible(c->user,i))count++;
        last=*c->highestBuildingId;
    }
    if(count<=0)return;
    const RandomGeneratorContext *r=c->random;RandomGeneratorValues *v=r->values;
    r->pool[*r->poolIndex]=v->random1_7Bit;
    ++*r->poolIndex;if(*r->poolIndex>=100)*r->poolIndex=0;
    uint32_t a=v->seed1,b=v->seed2;
    for(int j=0;j<31;j++){a=Step(a);b=Step(b);}
    v->seed1=a;v->random1_3Bit=a&7;v->random2_15Bit=b&0x7fff;
    v->random1_15Bit=a&0x7fff;v->random2_7Bit=b&0x7f;
    int32_t target=(int32_t)((a&0x7fff)%(uint32_t)count)+1;
    v->random1_7Bit=a&0x7f;v->seed2=b;v->random2_3Bit=b&7;
    int32_t seen=0;
    for(int32_t i=1;i<=last;i++){
        if(c->eligible(c->user,i)&&++seen==target){
            const BuildingTypeRecord *building=&c->buildings[i];
            MapRoadExistsWithinDistance(c->road,building->roadAccessX,building->roadAccessY,1,6);
            int32_t id=WalkerCreate(c->create,(uint8_t)*c->currentPlayer,Mummy,*c->road->resultX,*c->road->resultY,WalkerDirectionTop);
            WalkerQueryRecord *w=&c->create->walkers[id];w->buildingId=(int16_t)i;w->actionState=MummyActionRoaming;w->waitTicks=0;
            WalkerPatrolSetTarget(c->god,id);w->roamLength=0;return;
        }
        last=*c->highestBuildingId;
    }
}
