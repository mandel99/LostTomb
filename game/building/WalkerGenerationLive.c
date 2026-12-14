#include "building/WalkerGenerationLive.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingTypeIds.h"
#include "core/PercentageScale.h"
#include "core/PercentageAdjust.h"
#include "scenario/PlayerRecord.h"
#include <stddef.h>
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"

_Static_assert(sizeof(BuildingTypeRecord)==0x108,"building stride");
_Static_assert(sizeof(WalkerQueryRecord)==0x184,"walker stride");
_Static_assert(offsetof(BuildingTypeRecord,walkerId)==0x2a,"primary slot");
_Static_assert(offsetof(BuildingTypeRecord,housesCovered)==0x18,"coverage");
_Static_assert(offsetof(BuildingTypeRecord,walkerSpawnDelay)==0x32,"spawn delay");
_Static_assert(offsetof(BuildingTypeRecord,runtimeValueA6)==0xa6,"guild count");
_Static_assert(offsetof(WalkerQueryRecord,buildingId)==0x5a,"home building");
_Static_assert(offsetof(WalkerQueryRecord,monumentAction120)==0x120,"monument action");
_Static_assert(offsetof(BuildingTypeRecord,loadsStoredRender)==0x3c,"native stock word");
_Static_assert(offsetof(BuildingTypeRecord,secondaryInputStock)==0xcc,"secondary stock word");
_Static_assert(offsetof(BuildingTypeRecord,nativeC3)==0xc3,"warning byte");
_Static_assert(offsetof(BuildingTypeRecord,bazaarPotterySupply)==0x9e,"special slot 1");
_Static_assert(offsetof(BuildingTypeRecord,dockWalkerIds)==0xae,"dock slots");
_Static_assert(offsetof(WalkerQueryRecord,destinationPayload074)==0x74,"native payload");
_Static_assert(offsetof(BuildingTypeRecord,runtimeValueB4)==0xb4,"shipwright request / secondary market service");
_Static_assert(offsetof(BuildingTypeRecord,shipwrightBoatId)==0xb6,"storage / market secondary slot");
_Static_assert(offsetof(BuildingTypeRecord,farmProgress)==0x54,"shipwright build progress");
_Static_assert(offsetof(BuildingTypeRecord,linkedFerryBuildingId)==0xc4,"ferry link");
_Static_assert(offsetof(BuildingTypeRecord,storageId)==0xc1,"storage selector");
_Static_assert(offsetof(BuildingTypeRecord,industryOrientation)==0xaa,"temple road parameter");
_Static_assert(offsetof(WalkerQueryRecord,formationId)==0x11c,"ferry path ID");
_Static_assert(offsetof(WalkerQueryRecord,transportState124)==0x124,"ship construction state");
_Static_assert(offsetof(WalkerQueryRecord,hitPoints)==0x128 && offsetof(WalkerQueryRecord,maximumHitPoints)==0x12c,"ship hit points");
_Static_assert(offsetof(WalkerQueryRecord,nameId)==0x70 && offsetof(WalkerQueryRecord,nameGroup)==0x98,"priest name");
_Static_assert(offsetof(WalkerQueryRecord,carriedGoods)==0x9c && offsetof(WalkerQueryRecord,buyerAmounts)==0xbc,"buyer arrays");
_Static_assert(offsetof(WalkerQueryRecord,carrierStockIndex)==0x7a,"requested resource");
static ScenarioPlayerRuntime *Player(const WalkerGenerationLiveState *c){
    return (ScenarioPlayerRuntime *)(void *)c->players+*c->currentPlayer;
}
static void Warning(BuildingTypeRecord *b){if(b->housesCovered<=0)b->nativeC3=2;}
static bool HasRoadAccess(WalkerGenerationLiveState *c,int32_t id,int limit){
    BuildingTypeRecord *b=&c->buildings[id];
    if(!MapHasRoadAccess(c->road,b->x,b->y,b->size))return false;
    if(b->housesCovered<=limit)WorkCampSpawnFloodplainWalker(c->camp,id);
    return true;
}
static bool ValidSlot(WalkerGenerationLiveState *c,int32_t id,uint8_t type){
    BuildingTypeRecord *b=&c->buildings[id];
    if(b->walkerId<=0)return false;
    const WalkerQueryRecord *w=&c->walkers[b->walkerId];
    if(w->state&&(w->type==type||!w->type)&&w->buildingId==id)return true;
    b->walkerId=0;return false;
}
static int32_t Percent(WalkerGenerationLiveState *c,const BuildingTypeRecord *b){
    return ScaleValueToPercent(b->numWorkers,c->models[b->buildingType].laborers).value;
}
/* Native thresholds use strict > after incrementing an unsigned byte. */
static int32_t Interval(int32_t p,const uint8_t ticks[5]){
    if(p<1)return -1;
    return ticks[p>=100?0:p>=75?1:p>=50?2:p>=25?3:4];
}
static bool Delayed(WalkerGenerationLiveState *c,BuildingTypeRecord *b,const uint8_t ticks[5]){
    int32_t t=Interval(Percent(c,b),ticks);
    if(t<0)return false;
    uint8_t *delay=&b->walkerSpawnDelay;++*delay;return *delay>t;
}
static int32_t Spawn(WalkerGenerationLiveState *c,BuildingTypeRecord *b,int type,int dir,bool atBuilding){
    int32_t x=atBuilding?b->x:c->road->resultX,y=atBuilding?b->y:c->road->resultY;
    return WalkerCreate(c->create,b->player,type,x,y,(int8_t)dir);
}
static void Home(WalkerGenerationLiveState *c,int32_t w,int32_t id,uint8_t action,bool patrol){
    c->walkers[w].actionState=action;c->walkers[w].buildingId=(int16_t)id;
    if(patrol)WalkerPatrolSetTarget(c->patrol,w);
}
static void SpawnSlot(WalkerGenerationLiveState *c,int32_t id,int type,int16_t *slot,uint8_t action,bool patrol){
    BuildingTypeRecord *b=&c->buildings[id];b->walkerSpawnDelay=0;
    int32_t w=Spawn(c,b,type,0,false);*slot=(int16_t)w;Home(c,w,id,action,patrol);
}
static const uint8_t slow[5]={7,15,30,50,80}, fast[5]={3,7,15,29,44}, immediate[5]={0,1,3,7,15};
static const uint8_t middle[5]={5,10,20,35,60}, verySlow[5]={7,15,30,60,90}, triple[5]={6,12,20,40,70};
/* Service and resource cases, with their original entry addresses. */
static void Stocked(WalkerGenerationLiveState *c,int32_t id,int type,int model,bool second){
    BuildingTypeRecord *b=&c->buildings[id];Warning(b);
    if(ValidSlot(c,id,(uint8_t)type)||!HasRoadAccess(c,id,50)||!Delayed(c,b,slow))return;
    int32_t cost=c->models[model].walkerCost;
    if(b->loadsStoredRender<cost||(second&&b->secondaryInputStock<cost))return;
    b->loadsStoredRender=(int16_t)((uint16_t)b->loadsStoredRender-(uint16_t)cost);
    if(second)b->secondaryInputStock=(int16_t)((uint16_t)b->secondaryInputStock-(uint16_t)cost);
    SpawnSlot(c,id,type,&b->walkerId,12,true);
}
static void GenericService(WalkerGenerationLiveState *c,int32_t id,int type,int limit,const uint8_t ticks[5],bool checkSlot,uint8_t action,bool patrol){
    BuildingTypeRecord *b=&c->buildings[id];Warning(b);
    if(checkSlot&&ValidSlot(c,id,(uint8_t)type))return;
    if(HasRoadAccess(c,id,limit)&&Delayed(c,b,ticks))SpawnSlot(c,id,type,&b->walkerId,action,patrol);
}
static void Entertainment(WalkerGenerationLiveState *c,int32_t id,int n){
    BuildingTypeRecord *b=&c->buildings[id];Warning(b);
    if(BuildingFollowLink(c->buildings,id)!=id)return;
    if(n==1&&ValidSlot(c,id,Juggler))return;
    if(!HasRoadAccess(c,id,50))return;
    if(n==1){if(Delayed(c,b,fast)&&b->runtimeValueA7)SpawnSlot(c,id,Juggler,&b->walkerId,12,true);return;}
    if(b->bazaarPotterySupply&&b->bazaarJewelrySupply&&(n==2||b->bazaarLinenSupply))return;
    if(!Delayed(c,b,n==2?fast:triple))return;
    if(b->runtimeValueA7&&!b->bazaarPotterySupply){SpawnSlot(c,id,Juggler,&b->bazaarPotterySupply,12,true);if(n==2)return;}
    if(b->runtimeValueA8&&!b->bazaarJewelrySupply)SpawnSlot(c,id,Musician,&b->bazaarJewelrySupply,12,true);
    if(n==3&&b->bazaarLinenBuyerEnabled&&!b->bazaarLinenSupply)SpawnSlot(c,id,Dancer,&b->bazaarLinenSupply,12,true);
}
static void SpawnTowerSentry(WalkerGenerationLiveState *c,int32_t id){
    BuildingTypeRecord *b=&c->buildings[id];Warning(b);
    if(!HasRoadAccess(c,id,50)||b->numWorkers<=0)return;
    if(!b->walkerId4&&b->walkerId){int32_t w=Spawn(c,b,Ballista,0,true);b->walkerId4=(int16_t)w;c->walkers[w].buildingId=(int16_t)id;c->walkers[w].actionState=8;}
    (void)ValidSlot(c,id,Sentry);if(b->walkerId<=0)*c->soldiersAvailable=2;
}
static void Industry(WalkerGenerationLiveState *c,int32_t id,bool *farmSeen){
    BuildingTypeRecord *b=&c->buildings[id];Warning(b);
    if(!HasRoadAccess(c,id,50)||ValidSlot(c,id,DeliveryMan))return;
    int32_t payload=100;
    if((uint8_t)BuildingIsFarm(c->buildings,id)){
        payload=FarmHarvestLoads(c->farm,id);if(!payload)return;*farmSeen=true;
    }else if(!c->produced(c->user,id))return;
    c->startProduction(c->user,id);
    int32_t w=Spawn(c,b,DeliveryMan,4,false);uint8_t resource=b->resourceId;
    b->walkerId=(int16_t)w;c->walkers[w].actionState=CartPusherActionWaiting;c->walkers[w].destinationPayload074=(uint16_t)payload;
    c->walkers[w].resourceId=resource;c->walkers[w].buildingId=(int16_t)id;c->walkers[w].waitTicks=30;
    /* Native local byte is sticky across buildings in this tick. */
    if(*farmSeen&&b->buildingType==GrainFarm&&Player(c)->resourcePermissions[9]==0){
        w=Spawn(c,b,DeliveryMan,4,false);b->shipwrightBoatId=(int16_t)w;
        c->walkers[w].actionState=CartPusherActionWaiting;c->walkers[w].destinationPayload074=100;c->walkers[w].resourceId=9;c->walkers[w].buildingId=(int16_t)id;c->walkers[w].waitTicks=30;
    }
}
static void DockSlots(WalkerGenerationLiveState *c,int32_t id){
    BuildingTypeRecord *b=&c->buildings[id];Warning(b);if(!HasRoadAccess(c,id,50))return;
    int32_t p=Percent(c,b),want=p<=0?0:p<50?1:p<75?2:3,count=0;
    for(int i=0;i<3;i++){int16_t w=b->dockWalkerIds[i];if(!w)continue;
        if(c->walkers[w].type==Docker&&c->walkers[w].buildingId==id)++count;else b->dockWalkerIds[i]=0;}
    if(count>want){for(int i=2;i>=0;i--)if(b->dockWalkerIds[i]){c->walkers[b->dockWalkerIds[i]].state=WalkerStateDead;break;}return;}
    if(count==want)return;
    int32_t w=Spawn(c,b,Docker,4,false);Home(c,w,id,8,false);
    for(int i=0;i<3;i++)if(!b->dockWalkerIds[i]){b->dockWalkerIds[i]=(int16_t)w;break;}
}
static bool TempleBonus(WalkerGenerationLiveState *c,int32_t group,uint32_t upgrade){
    if(!Player(c)->templeComplexEnabled)return false;
    if(BuildingGroupIndex(c->buildings,Player(c)->templeComplexBuildingId)!=group)return false;
    return TempleUpgradePresent(c->buildings,Player(c)->templeComplexBuildingId,upgrade);
}
static void StockedPatrol(WalkerGenerationLiveState *c,int32_t id,int t){
    static const uint8_t expensive[5]={5,10,25,50,100};
    BuildingTypeRecord *b=&c->buildings[id];int type=t==ScribalSchool?0x1d:t==Library?0x1e:0x22;
    Warning(b);if(ValidSlot(c,id,(uint8_t)type)||!HasRoadAccess(c,id,50)||!Delayed(c,b,t==Mortuary?fast:expensive))return;
    int32_t cost=c->models[t].walkerCost;
    if(TempleBonus(c,t==Mortuary?3:2,t==Mortuary?1:2))cost=AdjustByPercentage(cost,c->models[t==Mortuary?68:67].walkerCost);
    if(b->loadsStoredRender<cost)return;
    b->loadsStoredRender=(int16_t)((uint16_t)b->loadsStoredRender-(uint16_t)cost);b->walkerSpawnDelay=0;
    if(t==ScribalSchool&&!*c->tutorialOverride&&*c->missionId==*c->tutorialMission&&!*c->tutorialBlocked&&*c->tutorialReady){*c->tutorialCounter=0;TutorialSetFlag(c->tutorial,12);}
    int32_t w=Spawn(c,b,type,0,false);b->walkerId=(int16_t)w;Home(c,w,id,1,true);
}
static void SpawnWaterCarrier(WalkerGenerationLiveState *c,int32_t id){
    static const uint8_t ticks[5]={1,3,7,15,29};
    BuildingTypeRecord *b=&c->buildings[id];WaterSupplyUpdateImage(c->waterSupply,id);Warning(b);
    if(ValidSlot(c,id,WaterCarrier)||!MapHasRoadAccess(c->road,b->x,b->y,b->size)||!b->farmWaterAccess)return;
    if(b->housesCovered<=50)WorkCampSpawnFloodplainWalker(c->camp,id);
    int32_t p=Percent(c,b);if(c->desirability[b->gridOffset]<30)p/=2;
    int32_t t=Interval(p,ticks);if(t>=0&&++b->walkerSpawnDelay>t)SpawnSlot(c,id,WaterCarrier,&b->walkerId,1,true);
}
static void ClearSecondary(WalkerGenerationLiveState *c,BuildingTypeRecord *b,int type){
    int w=b->runtimeValueB4;if(w&&(c->walkers[w].state!=WalkerStateAlive||c->walkers[w].type!=type))b->runtimeValueB4=0;
}
static void GoldCarrier(WalkerGenerationLiveState *c,int32_t id){
    BuildingTypeRecord *b=&c->buildings[id];Warning(b);ClearSecondary(c,b,FishingBoat);
    if(!HasRoadAccess(c,id,50)||ValidSlot(c,id,DeliveryMan)||!b->walkerSpawnDelay)return;
    b->walkerSpawnDelay=0;b->pyramidWorkerId64=0;
    Player(c)->exportsAccumulator+=100u;b->resourceId=Fish;
    int w=Spawn(c,b,DeliveryMan,4,false);c->walkers[w].actionState=CartPusherActionWaiting;c->walkers[w].destinationPayload074=100;
    if(TempleBonus(c,0,2))c->walkers[w].destinationPayload074=200;
    c->walkers[w].resourceId=7;b->walkerId=(int16_t)w;c->walkers[w].buildingId=(int16_t)id;c->walkers[w].waitTicks=30;
}
/* The native hut and meeting place (water_image_* hold their image base and
   the random grid) spawn the indigenous native and the native trader. */
static void WaterService(WalkerGenerationLiveState *c,int32_t id,int type){
    BuildingTypeRecord *b=&c->buildings[id];
    if(type==NativeHut){
        c->imageGrid[b->gridOffset]=(uint32_t)*c->waterImageBase+(c->waterImageFlags[b->gridOffset]&1u);
        if(ValidSlot(c,id,IndigenousNative)||b->subtype<=0)return;
    }else{
        MapPlaceSurfaceSquare(c->surface,(uint16_t)id,b->x,b->y,2,2,(uint32_t)*c->waterImageBase+2u,8);
        if(Player(c)->walkerGenerationSpawnGate<=0||ValidSlot(c,id,NativeTrader))return;
    }
    if(!MapFindPermittedNeighbor(c->water,b->x,b->y,b->size))return;
    if(++b->walkerSpawnDelay>(type==NativeHut?4:8))SpawnSlot(c,id,type==NativeHut?IndigenousNative:NativeTrader,&b->walkerId,10,false);
}
static void SpawnFromRecruiter(WalkerGenerationLiveState *c,int32_t id){
    static const uint8_t ticks[5]={8,12,16,32,48};
    BuildingTypeRecord *b=&c->buildings[id];Warning(b);
    if(!HasRoadAccess(c,id,100)||!Delayed(c,b,ticks))return;
    b->walkerSpawnDelay=0;(void)MapHasRoadAccess(c->road,b->x,b->y,b->size);
    if(!RecruiterCreateTowerSentry(c->recruiter,id))c->recruitSoldier(c->user,id);
}
/* 462B68 / 462E88: advance the two 31-bit LFSRs, matching native
 * store order. Seed_3 is untouched; the previous seven-bit value enters the pool. */
static int16_t GathererWait(RandomGeneratorContext *c){
    RandomGeneratorValues *v=c->values;
    int32_t i=*c->poolIndex;c->pool[i]=v->random1_7Bit;
    *c->poolIndex=i+1;if(*c->poolIndex>=100)*c->poolIndex=0;
    uint32_t a=v->seed1,b=v->seed2;
    for(int j=0;j<31;j++){a=(a>>1)|(((a^(a>>4))&1u)<<30);b=(b>>1)|(((b^(b>>4))&1u)<<30);}
    v->seed1=a;v->random1_3Bit=a&7;v->seed2=b;v->random2_15Bit=b&0x7fff;
    v->random1_15Bit=a&0x7fff;v->random2_7Bit=b&0x7f;v->random2_3Bit=b&7;
    v->random1_7Bit=a&0x7f;return (int16_t)((a&0x7fff)%30u);
}
static void Gatherers(WalkerGenerationLiveState *c,int32_t id,int t){
    BuildingTypeRecord *b=&c->buildings[id];Warning(b);
    if(!HasRoadAccess(c,id,50))return;
    const int16_t *permissions=Player(c)->resourcePermissions;
    if(BuildingResourceIsPermitted(c->buildings,id,permissions))return;
    int32_t p=Percent(c,b);if(p<1)return;
    bool first=t==WoodCutter;
    int32_t want=first?(p>=100?3:p>=50?2:1):(p>=100?5:p>=75?4:p>=50?2:1);
    if(!ValidSlot(c,id,DeliveryMan)&&(first?b->loadsStoredRender>=100:b->loadsStoredRender>50)){
        int32_t w=Spawn(c,b,DeliveryMan,4,false);b->walkerId=(int16_t)w;
        b->loadsStoredRender=(int16_t)((uint16_t)b->loadsStoredRender-100u);
        if(first)b->resourceId=Wood;
        c->walkers[w].actionState=CartPusherActionWaiting;c->walkers[w].resourceId=first?0x14:0x16;
        c->walkers[w].buildingId=(int16_t)id;c->walkers[w].waitTicks=30;c->walkers[w].destinationPayload074=100;
    }
    int32_t space=500-b->loadsStoredRender,cost=first?25:50;
    if(want*cost>space)want=space/cost;
    uint8_t type=first?0x4b:0x5a;
    if(b->runtimeValueA6>5)b->runtimeValueA6=(uint8_t)WalkerCountAssignedToBuilding(c->walkers,id,type);
    if(first){if(b->runtimeValueA6>=want||!*c->gathererEnabled4b)return;b->walkerSpawnDelay=0;}
    else{uint8_t enabled=*c->gathererEnabled5a;b->walkerSpawnDelay=0;if(!enabled)return;}
    while(b->runtimeValueA6<want){
        int32_t w=Spawn(c,b,type,0,false);c->walkers[w].actionState=LumberjackActionLookingForTree;c->walkers[w].buildingId=(int16_t)id;
        int16_t wait=GathererWait(c->random);++b->runtimeValueA6;c->walkers[w].waitTicks=wait;
    }
}
/* 4666CE: shipwright request flags and construction progress. */
static void SpawnFromShipwright(WalkerGenerationLiveState *c,int32_t id){
    BuildingTypeRecord *b=&c->buildings[id];Warning(b);
    if(!HasRoadAccess(c,id,50))return;
    uint16_t order=(uint16_t)b->runtimeValueB4;
    unsigned mode=order&0xf000u;
    if(!mode){
        int32_t type;
        if(c->boatOrderPop(c->user,id,&type))b->runtimeValueB4=(int16_t)(type|0x2000);
        else if(c->boatNeeded(c->user,&type)&&((type!=Transport&&type!=Warship)||b->loadsStoredRender>=100))b->runtimeValueB4=(int16_t)(type|0x1000);
        return;
    }
    if(mode!=0x1000&&mode!=0x2000){b->runtimeValueB4=0;return;}
    int32_t p=Percent(c,b),rate=p>=100?10:p>=75?8:p>=50?6:p>=25?4:p>0?2:0;
    int32_t type=order&0xfff;
    if(mode==0x1000){
        int32_t dest=c->boatDestination(c->user,(uint32_t)type);
        if(!dest){b->runtimeValueB4=0;b->farmProgress=0;return;}
        if(b->loadsStoredRender<100&&!*c->freeBoats&&type!=FishingBoat){
            int32_t wanted;rate=0;
            if(c->boatNeeded(c->user,&wanted)&&wanted==0x19){b->runtimeValueB4=0;b->farmProgress=0;}
        }
        b->farmProgress=(int16_t)((uint16_t)b->farmProgress+(uint16_t)rate);
        if(b->farmProgress<160)return;
        b->farmProgress=0;
        if(!c->waterNext(c->user,b->x,b->y,b->size))return;
        int32_t w=Spawn(c,b,type,0,false);
        WalkerQueryRecord *v=&c->walkers[w];v->actionState=8;
        if(type==FishingBoat){v->transportState124=0;v->hitPoints=*c->fishingBoatWork;v->maximumHitPoints=*c->fishingBoatWork;}
        else {b->loadsStoredRender=(int16_t)((uint16_t)b->loadsStoredRender-100u);if(type==Transport)c->boatInitTransport(c->user,w);else c->boatInitCombat(c->user,w);}
        v->buildingId=(int16_t)dest;c->buildings[dest].shipwrightBoatId=(int16_t)w;b->runtimeValueB4=0;
    }else{
        WalkerQueryRecord *v=&c->walkers[type];
        if(v->state==WalkerStateDead){b->runtimeValueB4=0;return;}
        if(b->loadsStoredRender<1&&!*c->freeBoats)return;
        int32_t hp=(int32_t)((uint32_t)v->hitPoints+(uint32_t)rate);v->hitPoints=hp;
        if(!*c->freeBoats)b->loadsStoredRender=(int16_t)((uint16_t)b->loadsStoredRender-1u);
        if(hp>=v->maximumHitPoints){v->hitPoints=v->maximumHitPoints;b->runtimeValueB4=0;v->actionState=8;}
    }
}
/* 466A65: ferry boat. Native evaluates both staffing percentages, but uses
 * only the first result for the interval. */
static void SpawnFerryBoat(WalkerGenerationLiveState *c,int32_t id){
    BuildingTypeRecord *b=&c->buildings[id];
    if(!HasRoadAccess(c,id,50))return;
    int32_t p=Percent(c,b),other=b->linkedFerryBuildingId;
    (void)Percent(c,&c->buildings[other]);
    if(other<0||p<1)return;
    int32_t delay=p>=100?3:p>=75?7:p>=50?15:p>=25?29:-1;
    if(++b->walkerSpawnDelay<=delay)return;
    b->walkerSpawnDelay=0;
    if(ValidSlot(c,id,FerryBoat)||!c->waterNext(c->user,b->x,b->y,b->size))return;
    int32_t w=Spawn(c,b,FerryBoat,0,false),path=c->ferryAllocate(c->user);
    b->walkerId=(int16_t)w;c->walkers[w].formationId=path;c->walkers[w].actionState=FerryActionIdle;
    for(int i=0;i<10;i++)c->ferryPathWords[path*11+i]=-1;
    c->walkers[w].buildingId=(int16_t)id;
}
/* 4650C9: stock carrier and walker 0x49 generation. */
static void StockGatherers(WalkerGenerationLiveState *c,int32_t id){
    BuildingTypeRecord *b=&c->buildings[id];Warning(b);
    if(!HasRoadAccess(c,id,100))return;
    int32_t p=Percent(c,b);if(p<1)return;
    int32_t want=p>=100?3:p>=75?2:p>=25?1:0;
    if(!ValidSlot(c,id,DeliveryMan)&&b->loadsStoredRender>0){
        int32_t w=Spawn(c,b,DeliveryMan,4,false);
        Player(c)->importsAccumulator+=100u;
        b->walkerId=(int16_t)w;WalkerQueryRecord *v=&c->walkers[w];
        v->actionState=CartPusherActionWaiting;v->resourceId=8;v->buildingId=(int16_t)id;v->waitTicks=30;v->destinationPayload074=100;
        if(TempleBonus(c,0,2))v->destinationPayload074=(uint16_t)(v->destinationPayload074*2u);
        b->loadsStoredRender=(int16_t)((uint16_t)b->loadsStoredRender-100u);b->resourceId=GameMeat;
    }
    int32_t space=500-b->loadsStoredRender;if(want*100>space)want=space/100;
    if(b->runtimeValueA6>5)b->runtimeValueA6=(uint8_t)WalkerCountAssignedToBuilding(c->walkers,id,Hunter);
    if(b->runtimeValueA6>=want)return;
    b->walkerSpawnDelay=0;
    while(b->runtimeValueA6<want){
        int32_t w=Spawn(c,b,Hunter,0,false);WalkerQueryRecord *v=&c->walkers[w];
        v->actionState=HunterActionResting;v->buildingId=(int16_t)id;
        (void)GathererWait(c->random);v->waitTicks=(int16_t)(c->random->values->random1_15Bit&31u);++b->runtimeValueA6;
    }
}
/* 4656EE: temples and temple complexes, priest names cycle per deity. */
static void SpawnPriest(WalkerGenerationLiveState *c,int32_t id){
    static const uint8_t ticks[5]={3,7,10,15,20};
    BuildingTypeRecord *b=&c->buildings[id];
    if(b->runtimeValue038)return;
    Warning(b);if(ValidSlot(c,id,Priest))return;
    if(b->buildingType>=TempleComplexOsiris&&b->buildingType<=TempleComplexBast){
        if(!c->templeRoad(c->user,b->x,b->y,b->industryOrientation))return;
    }else if(!MapHasRoadAccess(c->road,b->x,b->y,b->size))return;
    if(b->housesCovered<=50)WorkCampSpawnFloodplainWalker(c->camp,id);
    int32_t p=Percent(c,b),delay=c->models[b->buildingType].laborers<=0?7:Interval(p,ticks);
    if(delay<0||++b->walkerSpawnDelay<=delay)return;
    b->walkerSpawnDelay=0;
    int32_t w=Spawn(c,b,Priest,0,false);b->walkerId=(int16_t)w;Home(c,w,id,1,false);
    int32_t group=BuildingGroupIndex(c->buildings,(int16_t)id);
    if(group>=0&&group<5){
        int32_t *n=&c->priestNameCounters[4-group];
        c->walkers[w].nameId=(int16_t)*n;*n=(int32_t)((uint32_t)*n+1u);
        c->walkers[w].nameGroup=0x10a+group;if(*n>=16)*n=0;
    }
    WalkerPatrolSetTarget(c->patrol,w);
}
/* 464A17: market service and two buyer slots. 4671C0 maps food IDs
 * to WORD offsets within the market's native stock record. */
static const int8_t marketFoodSlot[19]={0,1,2,3,4,5,6,7,-1,-1,-1,-1,9,-1,8,-1,10,-1,11};
static int32_t StockWord(const BuildingTypeRecord *b,int slot){
    return slot<0?b->stockSlotNone:b->stockSlots[slot];
}
static bool BuyerActive(WalkerGenerationLiveState *c,int32_t id,int type){
    const WalkerQueryRecord *w=&c->walkers[id];return w->state==WalkerStateAlive&&(w->type==type||w->type==Citizen);
}
static void MarketBuyer(WalkerGenerationLiveState *c,int32_t id,int16_t *slot,int goods,int32_t serial,int32_t items[4]){
    BuildingTypeRecord *b=&c->buildings[id];
    if(*slot){if(!BuyerActive(c,*slot,BazaarBuyer))*slot=0;return;}
    if(*c->marketTick%8!=serial%8)return;
    (void)MapHasRoadAccess(c->road,b->x,b->y,b->size);
    uint8_t routesReady=0;int32_t dest=c->marketDestination(c->user,id,(uint8_t)goods,items,&routesReady);
    if(dest<=0)return;
    int32_t w=Spawn(c,b,BazaarBuyer,0,false);*slot=(int16_t)w;WalkerQueryRecord *v=&c->walkers[w];
    v->actionState=MarketBuyerActionToSource;v->buildingId=(int16_t)id;v->entertainmentBuildingId=(int16_t)dest;
    for(int i=0;i<4;i++){v->carriedGoods[i]=items[i]; /* native +9c */
        /* Native clears the two following arrays, +ac and +bc. */
        for(int j=0;j<4;j++)((uint8_t *)v)[0xac+4*i+j]=0;
        v->buyerAmounts[i]=0;}
    BuildingTypeRecord *target=&c->buildings[dest];
    if(!MapHasRoadAccess(c->road,target->x,target->y,target->size)&&!MapHasRoadAccess(c->road,target->x,target->y,3)){
        v->actionState=MarketBuyerActionReturnHome;v->destinationX=v->x;v->destinationY=v->y;
    }else{v->destinationX=(int16_t)c->road->resultX;v->destinationY=(int16_t)c->road->resultY;}
}
static void Market(WalkerGenerationLiveState *c,int32_t id,int32_t serial){
    static const uint8_t ticks[5]={2,3,4,5,10};
    BuildingTypeRecord *b=&c->buildings[id];int32_t items[4]={-1,-1,-1,-1};
    uint8_t second=c->marketImage(c->user,id);Warning(b);
    if(!HasRoadAccess(c,id,50))return;
    int32_t delay=Interval(Percent(c,b),ticks);if(delay<0)return;
    int32_t stock=0;
    for(int i=0;i<*c->marketFoodCount;i++){
        int32_t r=c->marketFoods[i];if(r)stock+=StockWord(b,r>=1&&r<=19?marketFoodSlot[r-1]:-1);
    }
    for(int i=0;i<4;i++)stock+=StockWord(b,8+i); /* the four goods slots */
    if(!ValidSlot(c,id,BazaarTrader)&&stock){
        if(++b->walkerSpawnDelay<=delay)return;
        SpawnSlot(c,id,BazaarTrader,&b->walkerId,1,true);
    }else c->marketSupply(c->user,id,10);
    MarketBuyer(c,id,&b->walkerId2,0,serial,items);
    MarketBuyer(c,id,&b->shipwrightBoatId,1,serial,items);
    if(second){
        if(!b->runtimeValueB4&&stock){int32_t w=Spawn(c,b,BazaarTrader,0,false);b->runtimeValueB4=(int16_t)w;Home(c,w,id,1,true);}
        else if(!BuyerActive(c,b->runtimeValueB4,BazaarTrader))b->runtimeValueB4=0;
    }
}
/* 462FCF / 4633A0: storage-yard and granary cart dispatch. */
static bool SlotValid(WalkerGenerationLiveState *c,int32_t id,int16_t *slot,int type){
    if(*slot<=0)return false;
    WalkerQueryRecord *w=&c->walkers[*slot];
    if(w->state&&(w->type==type||!w->type)&&w->buildingId==id)return true;
    *slot=0;return false;
}
static int32_t StorageCart(WalkerGenerationLiveState *c,BuildingTypeRecord *b){
    return WalkerCreate(c->create,b->player,Warehouseman,b->roadAccessX,b->roadAccessY,WalkerDirectionBottom);
}
static void StorageDispatch(WalkerGenerationLiveState *c,int32_t id,bool granary){
    BuildingTypeRecord *b=&c->buildings[id];
    bool first=SlotValid(c,id,&b->walkerId,Warehouseman),second=SlotValid(c,id,&b->shipwrightBoatId,Warehouseman);
    Warning(b);
    if(granary){if(!c->granaryRoad(c->user,b->x,b->y))return;}
    else{
        int32_t link=id;
        for(int i=0;i<8;i++){link=c->buildings[link].nextPartBuildingId;if(link)c->buildings[link].nativeC3=b->nativeC3;}
        if(!MapHasRoadAccess(c->road,b->x,b->y,b->size)&&!MapHasRoadAccess(c->road,b->x,b->y,3))return;
    }
    if(b->housesCovered<=100)WorkCampSpawnFloodplainWalker(c->camp,id);
    if(first&&second)return;
    int32_t a=0,bb=0,p1=100,p2=100,src1=0,src2=0;
    int32_t x=c->road->resultX,y=c->road->resultY;
    c->storageRequests(c->user,id,&a,&bb,&p1,&p2,&src1,&src2);
    int32_t r=c->storageSend(c->user,id,a,granary);
    c->road->resultX=x;c->road->resultY=y;
    if(r<0)return;
    if(r){
        if(first)return;
        int32_t w=StorageCart(c,b);WalkerQueryRecord *v=&c->walkers[w];
        int32_t limit=100;
        if(c->storageResourceStates[(size_t)b->storageId*0xc4u+(unsigned)r]==3){
            static const uint8_t special[12]={0,0,0,1,1,1,0,1,1,1,1,0};
            if((r<24||r>35||special[r-24])&&r!=12&&r!=28&&r!=10)limit=400;
        }
        v->actionState=WarehousemanActionIdle;v->resourceId=(uint8_t)r;
        int32_t amount;
        if(granary){amount=StockWord(b,r);if(amount>limit)amount=limit;}
        else{amount=c->yardAmount(c->user,id,r);if(limit<amount)amount=limit;else amount=c->yardAmount(c->user,id,r);}
        v->destinationPayload074=(uint16_t)amount;v->buildingId=(int16_t)id;b->walkerId=(int16_t)w;
        c->storageRemove(c->user,*c->currentPlayer,granary?id:(int16_t)id,v->resourceId,(int16_t)v->destinationPayload074,granary);
        return;
    }
    int32_t count=c->storageCount(c->user,a,bb);if(!count)return;
    uint8_t chooseSecond=0,preferFirst=0;uint32_t action=0;
    c->storageChoose(c->user,p1,p2,count,&chooseSecond,&preferFirst,&action);
    if(!action)return;
    int16_t *slot;int32_t resource;
    if(!first){if(!src1)return;slot=&b->walkerId;resource=a;}
    else{
        if(!chooseSecond||second)return;
        if(preferFirst){if(!src1)return;resource=a;}else{if(!src2)return;resource=bb;}
        slot=&b->shipwrightBoatId;
    }
    int32_t w=StorageCart(c,b);WalkerQueryRecord *v=&c->walkers[w];
    v->actionState=WarehousemanActionIdle;v->resourceId=0;v->carrierStockIndex=(uint8_t)resource;v->destinationPayload074=0;*slot=(int16_t)w;v->buildingId=(int16_t)id;
}
static bool GuildType(int type){return type==CarpentersGuild||type==BricklayersGuild||type==StonemasonsGuild||type==ArtisansGuild;}
/* 00462180..0046235F: two scans, before the active-building pass. */
static void Prelude(WalkerGenerationLiveState *c){
    *c->specialSpawned=0;*c->resetPlayerFlag=0;if(*c->soldiersAvailable>0)--*c->soldiersAvailable;
    (void)c->timeGetTime(c->user);int32_t top=*c->highestBuilding;
    for(int32_t i=1;i<=top;i++)if(GuildType(c->buildings[i].buildingType))c->buildings[i].runtimeValueA6=0;
    for(int32_t i=1;i<WalkerRecordCount;i++){
        WalkerQueryRecord *w=&c->walkers[i];if(!w->state)continue;
        int type=w->type==Carpenter?0xb1:w->type==Bricklayer?0xb2:w->type==StoneMason?0xb3:w->type==TombArtisan?0xe7:0;
        int id=w->buildingId;if(!type||id<=0||id>top)continue;
        BuildingTypeRecord *b=&c->buildings[id];++b->runtimeValueA6;
        if(b->buildingType==type&&b->runtimeValueA6>4){w->actionState=WalkerActionDying;w->monumentAction120=0;w->isGhost=1;}
    }
    (void)c->timeGetTime(c->user);(void)c->timeGetTime(c->user);
}
static void Pass(WalkerGenerationLiveState *c,int32_t id,bool *farmSeen,int32_t *marketSerial){
    BuildingTypeRecord *b=&c->buildings[id];int t=b->buildingType;
    if(t!=StorageRoom)b->nativeC3=0;
    switch(t){
    case HouseCommonManor:case HouseSpaciousManor:case HouseElegantManor:case HouseStatelyManor:case HouseModestEstate:case HousePalatialEstate:
        if(MapHasRoadAccess(c->road,b->x,b->y,b->size)&&++b->walkerSpawnDelay>40&&!*c->specialSpawned){b->walkerSpawnDelay=0;*c->specialSpawned=1;Home(c,Spawn(c,b,Scribe,4,false),id,1,true);}break;
    case SenetHouse:Stocked(c,id,SenetPlayer,0x20,false);break;
    case Zoo:Stocked(c,id,Zookeeper,0xe2,true);break;
    case Bandstand:Entertainment(c,id,2);break;case Booth:Entertainment(c,id,1);break;case Pavilion:Entertainment(c,id,3);break;
    case Conservatory:GenericService(c,id,Musician,50,fast,false,8,false);break;
    case DanceSchool:GenericService(c,id,Dancer,50,middle,false,8,false);break;
    case JugglerSchool:GenericService(c,id,Juggler,50,fast,false,8,false);break;
    case BullfightSchool:GenericService(c,id,SenetPlayer,50,verySlow,false,8,false);break;
    case ArchitectPost:GenericService(c,id,Architect,100,immediate,true,8,false);break;
    case Courthouse:GenericService(c,id,Magistrate,100,immediate,true,8,false);break;
    case PoliceStation:GenericService(c,id,Constable,100,immediate,true,8,false);break;
    case Firehouse:GenericService(c,id,Fireman,100,immediate,true,8,false);break;
    case Physician:GenericService(c,id,PhysicianWalker,50,fast,true,1,true);break;
    case Dentist:GenericService(c,id,DentistWalker,50,fast,true,1,true);break;
    case Apothecary:GenericService(c,id,Herbalist,50,fast,true,1,true);break;
    case MudTower:case BrickTower:case Tower:SpawnTowerSentry(c,id);break;
    case CarpentersGuild:GuildSpawnMonumentWorker(c->guild,id);break;
    case BricklayersGuild:GuildSpawnWalker50(c->guild,id);break;
    case StonemasonsGuild:GuildSpawnWalker51(c->guild,id);break;
    case ArtisansGuild:GuildSpawnArtisan(c->guild,id);break;
    case WorkCamp:WorkCampSpawnLaborers(c->camp,id);break;
    case BarleyFarm:case FlaxFarm:case GrainFarm:case LettuceFarm:case PomegranatesFarm:case ChickpeasFarm:case StoneQuarry:case LimestoneQuarry:case ClayPit:case Brewery:case Weaver:case Weaponsmith:case Jeweler:case Potter:case GoldMine:case GemstoneMine:case CattleRanch:case FigFarm:case PapyrusMaker:case Brickworks:case ChariotMaker:case GraniteQuarry:case CopperMine:case SandstoneQuarry:case HennaFarm:case LampMaker:case PaintMaker:Industry(c,id,farmSeen);break;
    case VillagePalace:case TownPalace:case TaxCollector:case TaxCollectorUp:case VillagePalaceUp:case TownPalaceUp:case CityPalace:{
        Warning(b);if(ValidSlot(c,id,TaxCollectorWalker)||!HasRoadAccess(c,id,50))break;
        int32_t delay=Interval(Percent(c,b),immediate);if(delay<0)break;
        int32_t baseId=Player(c)->walkerGenerationBaseBuildingId;int32_t p=Percent(c,&c->buildings[baseId]);
        if(++b->walkerSpawnDelay>delay){b->walkerSpawnDelay=0;if((b->buildingType==TaxCollector||b->buildingType==TaxCollectorUp)&&p>0){int32_t w=Spawn(c,b,TaxCollectorWalker,0,false);b->walkerId=(int16_t)w;Home(c,w,id,8,false);}}break;}
    case MissionPost:
        if(!ValidSlot(c,id,Missionary)&&MapHasRoadAccess(c->road,b->x,b->y,b->size)&&Player(c)->population>0){Player(c)->walkerGenerationSpawnGate=1;if(++b->walkerSpawnDelay>1)SpawnSlot(c,id,Missionary,&b->walkerId,1,true);}break;
    case TempleOsiris:case TempleRa:case TemplePtah:case TempleSeth:case TempleBast:case TempleComplexOsiris:case TempleComplexRa:case TempleComplexPtah:case TempleComplexSeth:case TempleComplexBast:case TempleGod5:case TempleComplexGod5:SpawnPriest(c,id);break;
    case StorageYard:case StorageYardUp:StorageDispatch(c,id,false);break;
    case Granary:case GranaryUp:StorageDispatch(c,id,true);break;
    case Bazaar:case BazaarUp:Market(c,id,++*marketSerial);break;
    case HuntingLodge:StockGatherers(c,id);break;
    case Shipwright:SpawnFromShipwright(c,id);break;
    case FerryLanding:SpawnFerryBoat(c,id);break;
    case Dock:case DockUp:DockSlots(c,id);break;
    case TransportWharf:case WarshipWharf:{Warning(b);int w=b->runtimeValueB4;if(w&&(c->walkers[w].state!=WalkerStateAlive||c->walkers[w].type!=(t==TransportWharf?0x4d:0x4e)))b->runtimeValueB4=0;(void)HasRoadAccess(c,id,50);break;}
    case WoodCutter:case ReedGatherer:Gatherers(c,id,t);break;
    case ScribalSchool:case Library:case Mortuary:StockedPatrol(c,id,t);break;
    case WaterSupply:SpawnWaterCarrier(c,id);break;
    case FishingWharf:GoldCarrier(c,id);break;
    case NativeHut:case NativeMeeting:WaterService(c,id,t);break;
    case Recruiter:SpawnFromRecruiter(c,id);break;
    case NativeCrops:c->nativeCrops(c->user,id);break;
    case Fort:c->recruitType(c->user,id);break;
    case WaterLift:case MilitaryAcademy:case MilitaryAcademy2:case MilitaryAcademy3:Warning(b);(void)HasRoadAccess(c,id,100);break;
    default:break; /* native default: no action beyond warning reset */
    }
}
/* 0x00462180 */
void WalkerGenerationLive(WalkerGenerationLiveState *c){
    Prelude(c);bool farmSeen=false;int32_t marketSerial=0;
    for(int32_t i=1;i<=*c->highestBuilding;i++)
        if(c->buildings[i].state==BuildingStateInUse)Pass(c,i,&farmSeen,&marketSerial);
    (void)c->timeGetTime(c->user);
    if(*c->resetPlayerFlag)Player(c)->osirisDoubleFarmYield=0;
}
