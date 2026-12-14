#include "walker/TargetHerdLive.h"
#include "walker/WalkerActionIds.h"
_Static_assert(sizeof(WalkerQueryRecord)==0x184,"walker stride");
_Static_assert(offsetof(WalkerQueryRecord,waitTicksNextTarget)==0x80,"target timer");
_Static_assert(offsetof(WalkerTypeProperties,missileRange)==0x18,"property offset");
int32_t WalkerCheckTargetLive(const WalkerTargetLive *c,int32_t id){
    if(*c->enabled<=0)return 0;
    WalkerQueryRecord *w=&c->walkers[id];
    if(w->actionState==WalkerActionFighting||w->actionState==WalkerActionDying||w->crossCountryTerrainTimer)return 0;
    w->waitTicksNextTarget=(uint8_t)(w->waitTicksNextTarget+1u);
    if(w->waitTicksNextTarget<40)return 0;
    w->waitTicksNextTarget=0;
    if(c->findTarget(c->user,id,c->properties[w->type].missileRange)<=0)return 0;
    if(*c->distance>10)return 0;
    w->actionState=AnimalActionMovingAlt;w->destinationX=w->x;w->destinationY=w->y;
    return 1;
}
static void RecordRandom(const RandomGeneratorContext *r,uint32_t value){
    int32_t i=*r->poolIndex;r->pool[i]=value;
    i=(int32_t)((uint32_t)i+1u);*r->poolIndex=i;
    if(i>=100)*r->poolIndex=0;
}
static uint32_t Lfsr31(uint32_t x){
    for(int i=0;i<31;++i)x=(x>>1)|(((x^(x>>4))&1u)<<30);
    return x;
}
static int32_t Approach(const HerdActionLive *c,WalkerQueryRecord *w,int32_t id,int32_t rings,uint32_t action){
    int32_t x,y;return MapRingActorStateSearch(c->search,w->x,w->y,3,c->approachKinds,0,&x,&y,rings,id,action,c->searchResultY);
}
static int32_t Herd(const HerdActionLive *c,WalkerQueryRecord *w,int32_t id,int32_t rings){
    int32_t x,y;return MapRingActorSearch(c->search,w->x,w->y,4,c->herdKinds,0,&x,&y,rings,id);
}
uint8_t WalkerHerdActionLive(const HerdActionLive *c,int32_t id){
    WalkerQueryRecord *w=&c->walkers[id];
    if(!(uint8_t)WalkerTypeIsHerdAnimal(w->type)||!w->state||w->actionState==AnimalActionKilled||w->actionState==WalkerActionDying)return 0;
    if(w->actionState==AnimalActionFleeing||w->actionState==AnimalActionFleeingAlt)return 1;
    CrtRandomSeed(c->crtRandom,c->milliseconds(c->user));
    int32_t other=Approach(c,w,id,1,16);
    RandomGeneratorValues *v=c->random.values;
    if(other){
        WalkerDetachSlotLink(c->walkers,c->slotWalkers,id);
        if(w->actionState!=AnimalActionAlert&&w->actionState!=AnimalActionAlertAlt){w->actionState=AnimalActionAlertAlt;w->reserved092[0]=0;return 1;}
        w->actionState=AnimalActionFleeing;
        RecordRandom(&c->random,v->random1_7Bit);
        uint32_t a=Lfsr31(v->seed1),b=Lfsr31(v->seed2);
        int16_t targetX=(int16_t)((uint16_t)c->walkers[other].destinationX+(a&3u)-2u);
        int32_t index=*c->random.poolIndex;
        c->random.pool[index]=a&127u;
        w->destinationX=targetX;
        index=(int32_t)((uint32_t)index+1u);*c->random.poolIndex=index;
        if(index>=100)*c->random.poolIndex=0;
        a=Lfsr31(a);b=Lfsr31(b);
        v->seed1=a;v->random1_3Bit=a&7u;v->seed2=b;v->random2_15Bit=b&32767u;
        v->random1_15Bit=a&32767u;v->random2_3Bit=b&7u;
        w->destinationY=(int16_t)((uint16_t)c->walkers[other].destinationY+(a&3u)-2u);
        v->random1_7Bit=a&127u;v->random2_7Bit=b&127u;
        return 1;
    }
    if(w->actionState!=AnimalActionAlert){
        if(Approach(c,w,id,3,AnimalActionAlert)){w->actionState=AnimalActionAlertAlt;w->reserved092[0]=0;return 1;}
        if(Herd(c,w,id,6)){w->actionState=AnimalActionAlert;w->reserved092[0]=0;return 1;}
        return 0;
    }
    other=Herd(c,w,id,2);
    if(other){
        RecordRandom(&c->random,v->random1_7Bit);
        uint32_t a=Lfsr31(v->seed1),b=Lfsr31(v->seed2);
        v->seed1=a;v->random1_3Bit=a&7u;v->seed2=b;v->random2_15Bit=b&32767u;
        v->random1_15Bit=a&32767u;v->random1_7Bit=a&127u;v->random2_7Bit=b&127u;v->random2_3Bit=b&7u;
        int16_t x,y;
        if(!(a&3u)&&c->findMeetingTile(c->user,w->x,w->y,c->walkers[other].x,c->walkers[other].y,&x,&y)){
            w->destinationX=x;w->destinationY=y;w->actionState=AnimalActionFleeing;return 1;
        }
    }
    if(w->actionState==AnimalActionAlert||w->actionState==AnimalActionAlertAlt){
        w->reserved092[0]=(uint8_t)(w->reserved092[0]+1u);
        if(w->reserved092[0]>20){WalkerDetachSlotLink(c->walkers,c->slotWalkers,id);w->actionState=AnimalActionIdle;}
    }
    return 0;
}
