#include "walker/HunterTargetLive.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include "building/TypeQueries.h"
_Static_assert(sizeof(HunterRule)==48,"rule stride");
_Static_assert(sizeof(WalkerQueryRecord)==388,"walker stride");
_Static_assert(offsetof(WalkerQueryRecord,attackTimer)==0x6b,"delay offset");
/* 004EAEC0: native type predicate subtracts 0x52, then sets AL only. */
uint32_t WalkerHunterTargetLive(HunterTargetContext *c,int32_t id){
    WalkerQueryRecord *w=&c->walkers[id];
    uint32_t upper=((uint32_t)w->type-0x52u)&~255u;
    if(!(uint8_t)WalkerTypeIsDangerousAnimal(w->type))return upper;
    if(!w->state||w->actionState==AnimalActionKilled||w->actionState==WalkerActionDying||w->actionState==WalkerActionFighting||w->actionState==PredatorActionFollowing)return upper;
    uint8_t tick=(uint8_t)(w->attackTimer+1u);w->attackTimer=tick;
    int32_t rule=(int32_t)*c->difficulty+(int32_t)(*c->mode&255u)*2;
    if((int32_t)tick<c->rules[rule].delay)return ((uint32_t)rule*48u)&~255u;
    int32_t radius=c->rules[rule].radius;w->attackTimer=0;
    CrtRandomSeed(c->random,c->timeMs(c->user));
    int32_t x,y;
    int32_t target=MapSpiralCallbackSearch(c->search,w->x,w->y,&x,&y,radius,(uint32_t)id,c->callback);
    if(!target)return 0;
    w->destinationX=c->walkers[target].x;w->destinationY=c->walkers[target].y;
    w->actionState=PredatorActionFollowing;w->waitTicks=(int16_t)((uint32_t)radius*18u);w->hunterPreyId=(int16_t)target;
    return ((uint32_t)target&~255u)|1u;
}
