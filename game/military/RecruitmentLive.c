#include "military/RecruitmentLive.h"
#include "military/FormationIds.h"
#include "walker/WalkerTypeIds.h"
#include "walker/WalkerMotionIds.h"
#include "core/IntegerClamp.h"
#include <stddef.h>
#include "walker/TerrainUsageIds.h"
#include "military/FormationRecord.h"
_Static_assert(offsetof(BuildingRecord,secondaryInputStock)==0xcc,"secondary stock");
static int32_t Diff(int32_t a,int32_t b) {return a>b?a-b:b-a;}
int32_t RecruiterCreateSoldierLive(const RecruitmentLiveContext *c,int32_t id) {
    BuildingRecord *b=&c->buildings[id];
    int noA=b->storedAmount<=0,noB=b->secondaryInputStock<=0;
    int32_t best=0,bestType=0,bestDistance=10000,academy=0;
    for(int32_t i=1;i<50;i++) {
        FormationRecord *f=&c->formations[i];
        if(f->state!=FormationStateInUse || !f->isLegion || f->requestEventId>=0) continue;
        int32_t t=f->recruitType;
        if(t<=LegionRecruitNone || f->shipWalkerId || (t==LegionRecruitCharioteers && noB) || (t==LegionRecruitInfantry && noA)) continue;
        const BuildingRecord *fort=&c->buildings[f->buildingId];
        int32_t dx=Diff(b->x,fort->x),dy=Diff(b->y,fort->y),d=dx>dy?dx:dy;
        *c->distanceDx=dx;*c->distanceDy=dy;
        if(t>bestType || (t==bestType && d<bestDistance)) {best=i;bestType=t;bestDistance=d;}
    }
    if(best) {
        FormationRecord *f=&c->formations[best];
        int32_t wid=WalkerCreate(c->create,b->player,f->walkerType,*c->resultX,*c->resultY,WalkerDirectionTop);
        WalkerRecord *w=&c->walkers[wid];
        int32_t t=f->walkerType;
        w->formationIndex=(int16_t)best;w->formationAtRest=1;
        if(t==Charioteer && b->secondaryInputStock>0) b->secondaryInputStock=(int16_t)(b->secondaryInputStock-100);
        else if(t==Infantry && b->storedAmount>0) b->storedAmount=(int16_t)(b->storedAmount-100);
        academy=c->findAcademy(c->userData,best);
        if(!academy) w->actionState=SoldierActionJoiningLegion;
        else {
            const BuildingRecord *a=&c->buildings[academy];
            if(!MapHasRoadAccess(c->road,a->x,a->y,a->size)) w->actionState=SoldierActionReturningToRest;
            else {
                /* Native global result aliases road context result; bind/sync at integration. */
                w->terrainUsage=TerrainUsageSoldier;w->actionState=SoldierActionGoingToAcademy;
                w->destinationX=(int16_t)*c->resultX;w->destinationY=(int16_t)*c->resultY;
                w->destinationGridOffset=(int32_t)((uint32_t)*c->gridOrigin+(uint32_t)w->destinationX+(uint32_t)w->destinationY*228u);
            }
        }
    }
    FormationCalculateFigures(c->counts);
    int32_t bonus=c->trainingBonusEax(c->userData,academy);
    if(!best) return 0;
    FormationRecord *f=&c->formations[best];
    int32_t morale=f->strength,n=f->memberCount;
    if(morale<25 && bonus==25) f->strength=(int16_t)Int32DivideRoundUp((n-1)*morale+25,n);
    else {
        int32_t numer=(int32_t)((uint32_t)((2*n-1)*morale)+(uint32_t)bonus),denom=2*n;
        if(Int32DivideRoundUp(numer,denom)<100) f->strength=(int16_t)Int32DivideRoundUp(numer,denom);
        else f->strength=100;
    }
    return 1;
}
