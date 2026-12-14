#include "walker/TargetExtensions.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingTypeIds.h"
#include <stddef.h>
#include "scenario/PlayerRecord.h"
_Static_assert(offsetof(BuildingTypeRecord, moneyValue)==0xb8,"building money layout");
_Static_assert(offsetof(BuildingTypeRecord, healthDistance4)==0xf4,"health layout");
int32_t CriminalFindTarget(const CriminalTargetLive *c,int32_t walker)
{
    const ScenarioPlayerRuntime *p=(const ScenarioPlayerRuntime *)(const void *)c->players+*c->currentPlayer;
    *c->count=0;
    int mansion=p->personalSavings>0, treasury=p->treasury>0;
    if(!mansion&&!treasury) return 0;
    for(int32_t id=1;id<4000;++id) {
        BuildingTypeRecord *b=&c->buildings[id];
        if(!b->state||!BuildingHasSpecialServiceKind(c->buildings,id)) continue;
        if(BuildingIsMansion(c->buildings,id)&&!mansion) continue;
        if(BuildingStoresTreasuryFunds(c->buildings,id)&&!treasury) continue;
        if((int32_t)b->moneyValue<=0) continue;
        int32_t tile=*c->gridOrigin+b->roadAccessX+b->roadAccessY*228;
        int32_t n=*c->count;
        c->buildingIds[n]=id; *c->count=n+1; c->tiles[n]=tile;
    }
    if(*c->count) {
        int32_t n=WalkerRouteToClosest(c->route,walker,c->tiles,*c->count);
        if(n>0) return c->buildingIds[n-1];
    }
    return 0;
}
void CityHealthSweep(const CityHealthSweepLive *c,int32_t rate)
{
    if(rate<3) rate=3; else if(rate>9) rate=9;
    int32_t highest=*c->highest;
    for(int32_t id=1;id<=highest;++id) {
        BuildingTypeRecord *b=&c->buildings[id];
        if(!b->houseSize) continue;
        b->houseMalariaRisk=(int32_t)((uint32_t)b->houseMalariaRisk+(uint32_t)(5000/(int32_t)((uint32_t)b->healthDistance4+1u)));
        b->housePlagueRisk=(int32_t)((uint32_t)b->housePlagueRisk+(uint32_t)(5000/(int32_t)((uint32_t)b->healthDistance4+1u)));
        int32_t cap=(int32_t)((uint32_t)b->healthDistance4*3u);
        uint8_t *v=&b->houseWaterService;
        if(cap<(int32_t)*v) *v=(uint8_t)cap;
    }
    for(int32_t id=1;id<2000;++id) {
        WalkerQueryRecord *w=&c->walkers[id];
        if(!w->state) continue;
        if(w->type==FishWalker) WalkerDetachFromTile(c->tileChain,id);
        else if(w->type==FishingBoat&&(w->actionState==FishingBoatActionSailing||w->actionState==FishingBoatActionFishing)) {
            w->waitTicks=0; w->actionState=FishingBoatActionReturning; w->destinationX=w->sourceX; w->destinationY=w->sourceY;
            WalkerDetachSlotLink(c->walkers,c->slotWalkers,id);
        }
    }
    *c->countdown=rate*816; *c->interval=rate*816;
    BuildingAdjustActiveRating004e8e80(c->buildings,-15);
}
void WalkerChooseRandomAction(const WalkerRandomActionLive *c,int32_t walker)
{
    uint8_t action=c->walkers[walker].actionState;
    uint32_t threshold=action==8?50u:action==19?90u:25u;
    const RandomGeneratorContext *r=c->random;
    RandomGeneratorValues *v=r->values;
    r->pool[*r->poolIndex]=v->random1_7Bit;
    *r->poolIndex=(int32_t)((uint32_t)*r->poolIndex+1u);
    if(*r->poolIndex>=100) *r->poolIndex=0;
    uint32_t a=v->seed1,b=v->seed2;
    for(int i=0;i<31;++i) {
        a=(a>>1)|(((a^(a>>4))&1u)<<30);
        b=(b>>1)|(((b^(b>>4))&1u)<<30);
    }
    v->seed1=a; v->random1_3Bit=a&7u; v->seed2=b;
    v->random2_15Bit=b&0x7fffu; v->random1_15Bit=a&0x7fffu;
    v->random2_7Bit=b&127u; v->random2_3Bit=b&7u; v->random1_7Bit=a&127u;
    c->apply(walker,c->actions[v->random1_15Bit%100u<threshold?0:1]);
}
int32_t LaborerFindPriorityJob(const LaborerPriorityLive *c,int32_t x,int32_t y,int32_t w)
{
    LaborerDispatchContext *d=c->dispatch;
    MonumentLaborerContext *m=d->monuments;
    int32_t n=c->pyramid(x,y,w); if(n) return n;
    int16_t stage=((const ScenarioPlayerRuntime *)(const void *)d->players+*d->currentPlayer)->sphinxStage;
    n=SphinxFindWorkForWalker(d->sphinxEntries,stage,m->buildings,m->walkers,w); if(n) return n;
    n=LaborerFindObeliskJob(d->jobs,w); if(n) return n;
    n=SunTempleFindWorkForLaborer(m,w); if(n) return n;
    n=LibraryFindBuildingForWalker(d->library,m->buildings,x,y,w,d->libraryCheck); if(n) return n;
    n=AbuSimbelFindWorkForLaborer(m,w); if(n) return n;
    n=LighthouseFindBuildingForWalker(d->lighthouse,m->buildings,x,y,w,d->lighthouseCheck); if(n) return n;
    for(int i=0;i<4;++i) { n=c->tomb[i](m->tombs[i]->self,x,y,w); if(n) return n; }
    n=CaesareumFindBuildingForWalker(d->caesareum,m->buildings,x,y,w,d->caesareumCheck); if(n) return n;
    return MausoleumFindWorkForWalker(m,w);
}
#include "walker/CrossCountrySetup.h"
uint32_t PyramidRetargetWorker(const PyramidRetargetLive *c,int32_t walker)
{
    WalkerQueryRecord *w=&c->walkers[walker];
    int32_t id=w->entertainmentBuildingId;
    BuildingTypeRecord *b=&c->buildings[id];
    uint32_t eax=(uint32_t)id*264u;
    if(b->buildingType!=Pyramid||b->pyramidWorkPhase<=1) return eax&0xffffff00u;
    int32_t x,y=walker;
    eax=c->findLevelTileEax(c->pyramid,id-b->subtype,&x,&y,1);
    if(!(uint8_t)eax) return eax;
    w->destinationX=(int16_t)x; w->destinationY=(int16_t)y;
    WalkerCrossCountrySetup(w,w->crossCountryX,w->crossCountryY,w->destinationX*15,(int16_t)y*15,0);
    w->roamLength=0;
    int16_t dest=c->buildingGrid[(int32_t)((uint32_t)*c->origin+(uint32_t)y*228u+(uint32_t)x)];
    w->entertainmentBuildingId=dest;
    c->buildings[dest].pyramidWorkerId64=(int16_t)walker;
    return ((uint32_t)(int32_t)dest&0xffffff00u)|1u;
}
