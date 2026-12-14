#include "walker/ChainCallbacks.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include "walker/WalkerTypeIds.h"
#include "core/StaticObjects.h"
#include "walker/WalkerStateIds.h"
#include "walker/TerrainUsageIds.h"

_Static_assert(offsetof(WalkerQueryRecord,hunterPreyId)==0x5e,"hunter target WORD");
_Static_assert(offsetof(WalkerQueryRecord,carrierStockIndex)==0x7a,"stock index BYTE");
_Static_assert(offsetof(BuildingTypeRecord,granaryFood56)==0x56,"native refunded stock");

/* Whole current/old Unit01462 C, preserving full DWORD desired type. */
int32_t WalkerFindTypeOnCurrentTile(const WalkerQueryRecord *walkers,
    const int16_t *heads,int32_t id,uint32_t type)
{
    int32_t target=heads[walkers[id].gridOffset];
    while(target>0){
        if((uint32_t)walkers[target].type==type)return target;
        target=walkers[target].nextWalkerIdOnSameTile;
    }
    return 0;
}

static void NextFrame(WalkerQueryRecord *a,uint8_t count)
{
    const uint8_t next=(uint8_t)(a->animationFrame+1u);
    a->animationFrame=next;if(next>=count)a->animationFrame=0;
}

/* Whole current/old ActorCallbacksChain C. Preserve every current-id reload. */
void WalkerHunterSpearTick(const WalkerChainCallbackContext *c)
{
    WalkerQueryRecord *walkers=c->motion->tileChain->walkers;
    int32_t id=*c->currentWalkerId,target,arrived,direction;
    WalkerQueryRecord *a=&walkers[id],*prey,*owner;
    a->useCrossCountry=1;
    const uint8_t age=(uint8_t)((uint8_t)a->progressOnTile+1u);
    a->progressOnTile=(int8_t)age;if((int8_t)age>104)a->state=WalkerStateDead;
    NextFrame(a,5);
    arrived=WalkerCrossCountryAdvance(c->motion,id,3);
    target=WalkerFindTypeOnCurrentTile(walkers,c->motion->tileChain->gridHeads,*c->currentWalkerId,Antelope);
    if(!target)target=WalkerFindTypeOnCurrentTile(walkers,c->motion->tileChain->gridHeads,*c->currentWalkerId,Birds);
    if(!target)target=WalkerFindTypeOnCurrentTile(walkers,c->motion->tileChain->gridHeads,*c->currentWalkerId,Ostrich);
    prey=&walkers[target];
    if(target&&prey->actionState!=AnimalActionKilled&&prey->actionState!=WalkerActionDying){
        prey->actionState=AnimalActionKilled;prey->waitTicks=0;a=&walkers[*c->currentWalkerId];
        owner=&walkers[a->ownerWalkerId];owner->hunterPreyId=(int16_t)target;owner->actionState=HunterActionToCarcass;
        owner->destinationX=prey->x;owner->destinationY=prey->y;
        /* Native event24 is ignored by the genuine47D350 zero-return body. */
        (void)NativeReturnZero0047d350();
        id=*c->currentWalkerId;walkers[id].state=WalkerStateDead;
    }else{
        id=*c->currentWalkerId;
        if(arrived){a=&walkers[id];owner=&walkers[a->ownerWalkerId];owner->actionState=HunterActionSearching;a->state=WalkerStateDead;}
    }
    a=&walkers[id];direction=(int32_t)((uint32_t)(int32_t)(int8_t)a->direction-(*c->orientation<<2));
    *c->relativeDirection=direction;
    if(direction<0){direction=(int32_t)((uint32_t)direction+32u);*c->relativeDirection=direction;}
    if(!*c->rotateSpear){a->imageId=(int32_t)(*c->spearSprite+a->animationFrame);a->cartImageId=0;}
    else{a->imageId=(int32_t)(*c->spearRotatedSprite+(uint32_t)direction);a->cartImageId=(int32_t)(*c->spearRotatedCart+(uint32_t)direction);}
}

void WalkerCarrierTick(const WalkerChainCallbackContext *c)
{
    WalkerQueryRecord *walkers=c->motion->tileChain->walkers;
    int32_t id=*c->currentWalkerId;
    WalkerQueryRecord *a=&walkers[id];
    const int32_t previous=a->leadingWalkerId,home=a->buildingId;
    const int32_t root=DeliveryBoyFindBuyer(walkers,id);
    id=*c->currentWalkerId;a=&walkers[id];a->isGhost=0;a->terrainUsage=TerrainUsageRoads;
    NextFrame(a,12);a->cartImageId=0;
    WalkerQueryRecord *p=&walkers[previous];
    if(previous<=0||p->actionState==WalkerActionDying)a->state=WalkerStateDead;
    else if(p->state!=WalkerStateAlive){
        a->state=WalkerStateDead;
        int16_t *stock=&c->buildings[home].granaryFood56[a->carrierStockIndex];
        *stock=(int16_t)((uint16_t)*stock+100u);
    }else if(p->type!=BazaarBuyer&&p->type!=DeliveryBoy)a->state=WalkerStateDead;
    else if(walkers[root].actionState!=WalkerActionWaitingForFerry&&walkers[root].actionState!=WalkerActionOnFerry){
        WalkerFollowChainSteps(c->motion,id,a->leadingWalkerId,1);id=*c->currentWalkerId;
    }
    if(walkers[root].actionState==WalkerActionWaitingForFerry)walkers[id].animationFrame=0;
    if(walkers[root].actionState==WalkerActionOnFerry)walkers[id].isGhost=1;
    if(p->isGhost)walkers[id].isGhost=1;
    a=&walkers[id];
    int32_t direction=(int8_t)a->direction<8?(int8_t)a->direction:(int8_t)a->previousDirection;
    direction=(int32_t)((uint32_t)direction-*c->orientation);*c->relativeDirection=direction;
    if(direction<0){direction=(int32_t)((uint32_t)direction+8u);*c->relativeDirection=direction;}
    if(a->actionState==WalkerActionDying){
        const int32_t frame=a->waitTicks/2;
        a->imageId=(int32_t)(*c->carrierSprite+96u+c->corpseFrames[frame]);
    }else a->imageId=(int32_t)(*c->carrierSprite+(uint32_t)a->animationFrame*8u+(uint32_t)direction);
}
