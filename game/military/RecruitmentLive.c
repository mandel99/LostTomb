#include "military/RecruitmentLive.h"
#include "military/FormationIds.h"
#include "walker/WalkerTypeIds.h"
#include "walker/WalkerMotionIds.h"
#include "core/IntegerClamp.h"
#include <stddef.h>
#include "walker/TerrainUsageIds.h"
_Static_assert(offsetof(FormationCountRecord,fields.recruitType)==0x46&&
    offsetof(FormationCountRecord,fields.strength)==0x7a&&
    offsetof(FormationCountRecord,fields.shipWalkerId)==0x84&&
    sizeof(FormationCountRecord)==0x90,"native formation fields");
_Static_assert(sizeof(FormationCountRecord)==0x90,"formation stride");
_Static_assert(offsetof(BuildingTypeRecord,secondaryInputStock)==0xcc,"secondary stock");
static int32_t Diff(int32_t a,int32_t b) {return a>b?a-b:b-a;}
int32_t RecruiterCreateSoldierLive(const RecruitmentLiveContext *c,int32_t id) {
    BuildingTypeRecord *b=&c->buildings[id];
    int noA=b->loadsStoredRender<=0,noB=b->secondaryInputStock<=0;
    int32_t best=0,bestType=0,bestDistance=10000,academy=0;
    for(int32_t i=1;i<50;i++) {
        FormationCountRecord *f=&c->formations[i];
        if(f->fields.state!=FormationStateInUse || !f->fields.flag42 || f->fields.deploymentStatus>=0) continue;
        int32_t t=f->fields.recruitType;
        if(t<=LegionRecruitNone || f->fields.shipWalkerId || (t==LegionRecruitCharioteers && noB) || (t==LegionRecruitInfantry && noA)) continue;
        const BuildingTypeRecord *fort=&c->buildings[f->fields.buildingId];
        int32_t dx=Diff(b->x,fort->x),dy=Diff(b->y,fort->y),d=dx>dy?dx:dy;
        *c->distanceDx=dx;*c->distanceDy=dy;
        if(t>bestType || (t==bestType && d<bestDistance)) {best=i;bestType=t;bestDistance=d;}
    }
    if(best) {
        FormationCountRecord *f=&c->formations[best];
        int32_t wid=WalkerCreate(c->create,b->player,f->fields.type,*c->resultX,*c->resultY,WalkerDirectionTop);
        WalkerQueryRecord *w=&c->walkers[wid];
        int32_t t=f->fields.type;
        w->formationIndex=(int16_t)best;w->formationAtRest=1;
        if(t==Charioteer && b->secondaryInputStock>0) b->secondaryInputStock=(int16_t)(b->secondaryInputStock-100);
        else if(t==Infantry && b->loadsStoredRender>0) b->loadsStoredRender=(int16_t)(b->loadsStoredRender-100);
        academy=c->findAcademy(c->userData,best);
        if(!academy) w->actionState=SoldierActionJoiningLegion;
        else {
            const BuildingTypeRecord *a=&c->buildings[academy];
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
    FormationCountRecord *f=&c->formations[best];
    int32_t morale=f->fields.strength,n=f->fields.memberCount;
    if(morale<25 && bonus==25) f->fields.strength=(int16_t)Int32DivideRoundUp((n-1)*morale+25,n);
    else {
        int32_t numer=(int32_t)((uint32_t)((2*n-1)*morale)+(uint32_t)bonus),denom=2*n;
        if(Int32DivideRoundUp(numer,denom)<100) f->fields.strength=(int16_t)Int32DivideRoundUp(numer,denom);
        else f->fields.strength=100;
    }
    return 1;
}
