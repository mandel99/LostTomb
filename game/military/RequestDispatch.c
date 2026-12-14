#include "military/RequestDispatch.h"
#include "walker/WalkerMotionIds.h"
#include "walker/WalkerTypeIds.h"
#include <stddef.h>
#include <string.h>
#include "walker/WalkerStateIds.h"
#include "military/FormationIds.h"
#include "commerce/EmpireQueries.h"

_Static_assert(sizeof(NativeLegionRecord)==144 &&
    offsetof(NativeLegionRecord,deploymentBlocked)==3 &&
    offsetof(NativeLegionRecord,memberIds)==8 &&
    offsetof(NativeLegionRecord,memberCount)==40 &&
    offsetof(NativeLegionRecord,orderX)==50 &&
    offsetof(NativeLegionRecord,orderY)==52 &&
    offsetof(NativeLegionRecord,kind)==66 &&
    offsetof(NativeLegionRecord,empireService)==103 &&
    offsetof(NativeLegionRecord,deploymentStatus)==130,
    "native formation dispatch fields");
_Static_assert(sizeof(WalkerQueryRecord)==388 &&
    offsetof(WalkerQueryRecord,state)==14 &&
    offsetof(WalkerQueryRecord,owner)==15 &&
    offsetof(WalkerQueryRecord,actionState)==56 &&
    offsetof(WalkerQueryRecord,shipFormationId092)==146 &&
    offsetof(WalkerQueryRecord,requestEventId)==306 &&
    sizeof(ScenarioEvent)==124 &&
    offsetof(ScenarioEvent,routeRuntimeValue)==28 &&
    offsetof(EmpireRouteRecord,kind)==320,
    "native walker/event dispatch fields");

void FormationLegionsDispatchToRequest(
    const MilitaryRequestDispatchContext *c,int32_t eventId)
{
    if(eventId<0 || eventId>=*c->eventCount) return;
    const int32_t route=c->events[eventId].routeRuntimeValue;
    if(route<0 || route>=50) return;
    const int naval=c->routes[route].kind==EmpireRouteSea;
    LegionRequestContext *const legions=c->legions;
    for(int32_t id=1;id<50;++id){
        NativeLegionRecord *const f=&legions->formations[id];
        if(f->state!=FormationStateInUse || f->kind==0 || f->empireService==0 ||
            f->memberCount==0 || f->deploymentStatus>=0) continue;
        const int onShip=FormationLegionIsOnShip(f->memberIds,
            legions->walkers)!=0;
        if(naval!=onShip) continue;
        f->deploymentStatus=(int16_t)eventId;
        f->deploymentBlocked=0;
        if(onShip){
            const int32_t ship=WalkerFindLegionTransportShip(
                legions,id);
            /* Parent overwrites the child's2000 miss sentinel with zero. */
            *legions->currentWalkerId=ship;
            if(ship!=0) legions->walkers[ship].actionState=TransportShipActionLeaving;
        }else{
            f->orderX=*c->cityX;
            f->orderY=*c->cityY;
            for(int32_t i=0;i<f->memberCount;++i){
                int16_t walker;
                /* Original BYTE count is not capped at the16 roster slots. */
                memcpy(&walker,(const uint8_t *)legions->formations+
                    (size_t)id*144+8+(size_t)i*2,sizeof(walker));
                if(walker<=0) continue;
                WalkerQueryRecord *const w=&legions->walkers[walker];
                if(w->state!=WalkerStateAlive || w->actionState==WalkerActionDying) continue;
                w->actionState=SoldierActionLeavingForKingdom;
                WalkerDetachSlotLink(legions->walkers,
                    c->slotWalkers,walker);
            }
        }
    }
    if(naval){
        const uint32_t player=*c->currentPlayer;
        *legions->currentWalkerId=2000;
        for(int32_t id=1;id<2000;++id){
            WalkerQueryRecord *const w=&legions->walkers[id];
            if(w->state!=WalkerStateUnused && w->type==Warship && (uint32_t)w->owner==player &&
                w->kingdomService!=0 && w->requestEventId<0){
                w->requestEventId=(int16_t)eventId;
                w->actionState=WarshipActionLeaving;
            }
        }
    }
}
