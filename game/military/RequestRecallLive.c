#include "military/RequestRecallLive.h"
#include "walker/WalkerTypeIds.h"
#include "walker/WalkerMotionIds.h"
#include "military/TransportBoats.h"
#include "military/FormationIds.h"
#include "walker/WalkerStateIds.h"
#include "military/FormationRecord.h"
void FormationRecallRequestLive(const RequestRecallLive *c,int32_t request)
{
    FormationRecord *f=c->legions->formations;WalkerRecord *w=c->legions->walkers;
    for(int32_t i=1;i<50;i++){
        FormationRecord *r=&f[i];
        if(r->state!=FormationStateInUse||!r->isLegion||r->requestEventId!=request)continue;
        r->requestEventId=-1;
        if(!FormationLegionIsOnShip(r->memberIds,w)){
            unsigned n=r->memberCount;
            for(unsigned j=0;j<n;j++){int32_t id=r->memberIds[j];if(id>0&&w[id].state==WalkerStateAlive&&w[id].actionState!=WalkerActionDying)w[id].actionState=SoldierActionReturningFromKingdom;}
        }else{
            int32_t id=WalkerFindLegionTransportShip(c->legions,i);
            /* The ship sails back towards the formation's position (+0x2E/+0x30). */
            if(id){WalkerRecord *a=&w[id];int32_t x=0,y=0;
                a->sourceX=a->x;a->sourceY=a->y;
                LegionWaterFarthestOnLine(c->line,a->x,a->y,r->x,r->y,&x,&y);
                a->destinationX=(int16_t)x;a->destinationY=(int16_t)y;
                a->shipLandingX=r->x;a->shipLandingY=r->y;a->actionState=TransportShipActionRelanding;
            }
        }
    }
    int32_t oldX=*c->mapResultX,oldY=*c->mapResultY;
    for(int32_t i=1;i<2000;i++){
        WalkerRecord *a=&w[i];
        if(!a->state||a->type!=Warship||a->requestEventId!=request||a->owner!=*c->currentPlayer)continue;
        a->sourceX=a->x;a->sourceY=a->y;
        const BuildingRecord *b=&c->buildings[a->buildingId];
        MapWaterTileNextTo(c->ferry,b->x,b->y,b->size);
        a->destinationX=(int16_t)*c->mapResultX;a->destinationY=(int16_t)*c->mapResultY;
        a->requestEventId=-1;*c->mapResultX=oldX;*c->mapResultY=oldY;a->actionState=WarshipActionReturning;
    }
}
