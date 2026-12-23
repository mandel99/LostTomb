#include "walker/LaborerWorkLive.h"
#include "walker/WalkerActionIds.h"
#include "building/BuildingTypeIds.h"
#include "building/BuildingStateIds.h"
#include "simulation/FloodStateIds.h"
#include "walker/WalkerStateIds.h"
#include "commerce/ResourceIds.h"
#include "monuments/Definitions.h"
_Static_assert(sizeof(BuildingRecord)==0x108 &&
    offsetof(BuildingRecord,farmLaborerId)==0xb4 &&
    offsetof(BuildingRecord,farmLaborDays)==0xa7 &&
    offsetof(BuildingRecord,pyramidWorkPhase)==0x55,
    "building layout");
static int32_t Distance(const LaborerWorkLive *c,int32_t walker,int32_t building)
{
    const WalkerRecord *w=&c->walkers[walker];
    const BuildingRecord *b=&c->buildings[building];
    int32_t dx=(int32_t)w->x-b->x,dy=(int32_t)w->y-b->y;
    if(dx<0)dx=-dx;
    if(dy<0)dy=-dy;
    *c->distanceDx=dx;*c->distanceDy=dy;
    return dx>dy?dx:dy;
}
static LaborerWorkCheck WorkCheck(const LaborerWorkOperations *o,int16_t type)
{
    switch(type) {
    case SunTemple:return o->sunTemple;
    case Caesareum:return o->caesareum;
    case Lighthouse:return o->lighthouse;
    case AlexandriaLibrary:return o->library;
    case Mausoleum:return o->mausoleum;
    case SmallRoyalTomb:return o->smallRoyalTomb;
    case MediumRoyalTomb:return o->mediumRoyalTomb;
    case LargeRoyalTomb:return o->largeRoyalTomb;
    case GrandRoyalTomb:return o->grandRoyalTomb;
    default:return 0;
    }
}
static void CollectFarms(const LaborerWorkLive *c,int32_t walker)
{
    const LaborerWorkOperations *o=c->ops;void *u=o->userData;
    for(int32_t i=1;i<=*c->highestBuilding;++i) {
        BuildingRecord *b=&c->buildings[i];
        if(b->state!=BuildingStateInUse || !o->isFarm(u,i) || !o->activeOccupant(u,i) ||
            b->farmLaborerId!=0 || o->resourcePermitted(u,i)!=0 ||
            b->distanceFromEntry==0 || !o->roadAccess(u,b->x,b->y,b->size)) continue;
        if(Distance(c,walker,i)>40 || *c->locustCountdown>0 || b->farmLaborDays>=48) continue;
        int32_t count=*c->candidateCount;
        c->candidateIds[count]=(int16_t)i;
        *c->candidateCount=count+1;
        /* Native saturates at 499, retaining a spare final slot. */
        if(*c->candidateCount>=500)*c->candidateCount=499;
    }
}
static void CollectMonuments(const LaborerWorkLive *c,int32_t walker,int32_t *masons)
{
    const LaborerWorkOperations *o=c->ops;void *u=o->userData;
    for(int32_t i=1;i<=*c->highestBuilding;++i) {
        BuildingRecord *b=&c->buildings[i];
        if(b->state!=BuildingStateInUse)continue;
        int32_t mason=0;uint8_t eligible=0;
        if(b->buildingType==Pyramid) {
            if(b->pyramidWorkPhase<=1) {
                mason=o->waitingMason(u,i,0);eligible=(uint8_t)(mason!=0);
            }else{
                int32_t x,y;eligible=o->levelTile(u,i,&x,&y,1);
            }
            int32_t count=*c->candidateCount;
            if(eligible && count<500) {
                c->candidateIds[count]=(int16_t)i;masons[count]=mason;*c->candidateCount=count+1;
            }
            i+=(*c->pyramidStyle==5?c->mastabaParts:c->pyramidParts)[b->pyramidSizeVariant]-1;
        }else{
            LaborerWorkCheck fn=WorkCheck(o,b->buildingType);
            if(fn && fn(u,i,walker,0)) {
                int32_t count=*c->candidateCount;
                if(count<500){c->candidateIds[count]=(int16_t)i;masons[count]=0;*c->candidateCount=count+1;}
            }
        }
    }
}
static void Assign(const LaborerWorkLive *c,int32_t walker,int32_t building,int32_t mason)
{
    const LaborerWorkOperations *o=c->ops;void *u=o->userData;
    WalkerRecord *w=&c->walkers[walker];
    BuildingRecord *b=&c->buildings[building];
    if(o->isFarm(u,building)) {
        if(!o->roadNearby(u,b->x,b->y,b->size,2)){w->state=WalkerStateDead;return;}
        int16_t x=(int16_t)*c->resultX;
        b->farmLaborerId=(int16_t)walker;
        int32_t current=*c->currentWalker;
        w->entertainmentBuildingId=(int16_t)building;w->actionState=LaborerActionGoingToFarm;
        w->destinationX=x;
        /* Native writes Y through the global current walker, not the argument. */
        c->walkers[current].destinationY=(int16_t)*c->resultY;w->roamLength=0;
        return;
    }
    if(b->buildingType==Pyramid) {
        if(b->pyramidWorkPhase>1) {
            w->entertainmentBuildingId=(int16_t)building;w->leadingWalkerId=0;
            w->actionState=LaborerActionHaulingToPyramid;w->waitTicks=0;
            (void)o->pyramidTarget(u,walker,building);return;
        }
        WalkerRecord *m=&c->walkers[mason];
        uint8_t pending=o->pendingPiece(u,c->buildingGrid[m->gridOffset]);
        /* 004BF671 reads walker +0x20, not the building index. */
        int32_t style=*c->pyramidStyle;
        int32_t resource=pending?((style==PyramidStyleMudbrick||style==PyramidStyleMastaba)?Bricks:24):style==3?PlainStone:style==5?Bricks:Limestone;
        int32_t storage=o->storageSource(u,building,resource,1);
        if(!storage){w->state=WalkerStateDead;return;}
        w->carrierStockIndex=(uint8_t)resource;w->carriedAmount=0;
        w->entertainmentBuildingId=(int16_t)storage;w->leadingWalkerId=(int16_t)mason; /* native stores the paired mason (native stores the mason id), not the building */
        int16_t x=(int16_t)*c->resultX;w->actionState=LaborerActionGoingToStorage;w->waitTicks=0;
        w->destinationX=x;w->destinationY=(int16_t)*c->resultY;w->roamLength=0;
        o->detachSlot(u,walker);m->leadingWalkerId=(int16_t)walker;return;
    }
    LaborerWorkCheck fn=WorkCheck(o,b->buildingType);
    if(fn && !fn(u,building,walker,1))w->state=WalkerStateDead;
}
/* 0x004BEEB0 */
void LaborerFindWorkLive(const LaborerWorkLive *c,int32_t walker)
{
    const LaborerWorkOperations *o=c->ops;void *u=o->userData;
    for(;;) {
        int32_t masons[500]={0}; /* farm candidates do not consume the native uninitialized local. */
        *c->candidateCount=0;
        int32_t flood=*c->floodState;
        if(flood!=FloodStateImminent && flood!=FloodStateRising && flood!=FloodStateCrest && *c->highestBuilding>=1)CollectFarms(c,walker);
        if(*c->candidateCount==0)CollectMonuments(c,walker,masons);
        if(*c->candidateCount<=0){c->walkers[walker].state=WalkerStateDead;break;}
        int32_t best=0,bestMason=0,bestDistance=10000;
        uint8_t retry=0;
        *c->candidateCursor=0;
        while(*c->candidateCursor<*c->candidateCount) {
            int32_t i=*c->candidateCursor;
            int32_t id=c->candidateIds[i],mason=masons[i];
            *c->candidateCursor=i+1;
            BuildingRecord *b=&c->buildings[id];
            WalkerRecord *w=&c->walkers[walker];
            int32_t d=Distance(c,walker,id);
            if(o->isFarm(u,id))d+=b->farmLaborDays;
            if(d>=bestDistance)continue;
            if(o->isFarm(u,id) && !o->routeExists(u,w->x,w->y,b->roadAccessX,b->roadAccessY)) {
                b->farmLaborerId=-1;retry=1;continue;
            }
            bestDistance=d;best=id;bestMason=mason;
        }
        if(best){Assign(c,walker,best,bestMason);break;}
        if(!retry){c->walkers[walker].state=WalkerStateDead;break;}
    }
    for(int32_t i=1;i<=*c->highestBuilding;++i) {
        BuildingRecord *b=&c->buildings[i];
        if(b->state==BuildingStateInUse && o->isFarm(u,i) && b->farmLaborerId<0)b->farmLaborerId=0;
    }
}
