#include "map/TerrainFlags.h"
#include "walker/FollowAndAttackLive.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include "walker/WalkerTypeIds.h"
/* 004B23C0 */
void WalkerFollowCloselyLive(const FollowerLive *c,int32_t id,int32_t leader,int32_t amount,int32_t delay){
    WalkerRecord *w=c->walkers+id,*l=c->walkers+leader;
    for(;;){
        if(w->x==w->sourceX&&w->y==w->sourceY)w->isGhost=1;
        if(w->monumentWalkMode==0)break;
        if(l->monumentWalkMode!=0){
            if(w->monumentToBuilding==l->monumentToBuilding){
                if((int32_t)((uint32_t)(int32_t)w->monumentTravelProgress+(uint32_t)delay)<l->monumentTravelProgress)
                    (void)MonumentWorkerAdvanceTravel(c->monument,id,(int16_t)amount);
                goto frame;
            }
            if(w->monumentToBuilding==l->monumentFromBuilding&&
                !MonumentWorkerAdvanceTravel(c->monument,id,(int16_t)amount))goto frame;
            goto sync;
        }
        c->debug(c->debugText);w->monumentWalkMode=0;
    }
    if(l->monumentWalkMode){w->progressOnTile=(int8_t)((uint8_t)w->progressOnTile+1u);if(w->progressOnTile<=8)goto frame;w->progressOnTile=0;goto sync;}
    int32_t phase=(int32_t)((uint32_t)(int32_t)l->progressOnTile-(uint32_t)delay);
    if(phase<0)phase=(int32_t)((uint32_t)phase+15u);
    w->progressOnTile=(int8_t)phase;
    if(w->progressOnTile==8){
        WalkerDetachFromTile(c->chain,id);
        int16_t nx=l->x;int32_t base=*c->mapBase;int16_t ox=w->x,oy=w->y;
        w->x=nx;w->y=l->y;w->gridOffset=(int32_t)((uint32_t)base+(uint32_t)(int32_t)w->x+(uint32_t)((int32_t)w->y*228));
        if(w->x!=ox||w->y!=oy){w->previousX=ox;w->previousY=oy;}
        WalkerAttachToTile(c->chain,id);
        uint32_t t=c->terrain[w->gridOffset];
        if(!(t&(TerrainFlagRoad|TerrainFlagMonumentFloor)))w->isOnRoad=0;
        else{w->isOnRoad=1;if(t&TerrainFlagWater){uint8_t bridge=c->bridge[w->gridOffset];w->heightAdjustedTicks=0x12;
            /* 004B27BC: 1,4=>15;2=>27;3,6=>14;5=>30. */
            switch(bridge){case 0:w->targetHeight=0;break;case 1:case 4:w->targetHeight=15;break;case 2:w->targetHeight=27;break;
            case 3:case 6:case 7:case 8:case 9:case 10:w->targetHeight=14;break;case 5:case 13:w->targetHeight=30;break;default:w->targetHeight=36;break;}
        }}
    }
    if(w->progressOnTile==0){w->previousDirection=w->direction;w->direction=l->direction;}
    if(w->heightAdjustedTicks){--w->heightAdjustedTicks;if(w->heightAdjustedTicks){w->isGhost=1;if(w->currentHeight<w->targetHeight)++w->currentHeight;if(w->currentHeight>w->targetHeight)--w->currentHeight;goto frame;}}
    else if(w->currentHeight){--w->currentHeight;goto frame;}
    w->isGhost=0;goto frame;
sync:
    w->monumentWalkMode=l->monumentWalkMode;w->monumentTravelLength=l->monumentTravelLength;
    {int32_t p=(int32_t)((uint32_t)(int32_t)l->monumentTravelProgress-(uint32_t)delay);w->monumentTravelProgress=(int16_t)(p<0?0:p);}
    w->monumentFromBuilding=l->monumentFromBuilding;w->monumentToBuilding=l->monumentToBuilding;
    w->monumentFromPosition=l->monumentFromPosition;w->monumentToPosition=l->monumentToPosition;w->direction=l->direction;
    (void)MonumentWorkerAdvanceTravel(c->monument,id,0);
frame:
    w->animationFrame=l->animationFrame;
}
static int32_t Distance(int16_t a,int16_t b){int32_t d=(int32_t)a-b;return d<0?-d:d;}
static int GroundTroop(uint8_t t){return t>=0x0b&&t<=Charioteer;}
/* 004AE650 */
void EnemyWarshipAttackLive(const EnemyWarshipAttackLiveState *c,int32_t id,int32_t *moving){
    WalkerRecord *w=c->walkers+id;
    if(w->shipOrder!=9){
        if(w->shipOrder!=0x10)return;
        int32_t target=c->findTarget(id,228);if(!target){w->actionState=InvaderWarshipActionPatrolling;return;}
        WalkerRecord *t=c->walkers+target;
        uint8_t blocked=c->water[(uint32_t)*c->mapBase+(uint32_t)(int32_t)t->x+(uint32_t)((int32_t)t->y*228)]==255;
        uint8_t type=t->type;
        if((GroundTroop(type)||type==Transport||type==Warship)&&(CrtRandomNext(c->random)&1u))w->waitTicksNextTarget=(uint8_t)((int32_t)((uint32_t)*c->month+1u)%12);
        if(GroundTroop(t->type)){w->destinationX=w->x;w->destinationY=w->y;}
        else if(blocked){int32_t tx=t->x-(w->x<t->x),ty=t->y-(w->y<t->y),slot;
            if(WalkerRouteGetFirstAvailable(c->walkers,target,c->routeOwners,&slot)&&c->waterRoute(slot,w->x,w->y,tx,ty,0)){w->destinationX=(int16_t)tx;w->destinationY=(int16_t)ty;}
            else{w->destinationX=w->x;w->destinationY=w->y;}
        }else{w->destinationX=t->x;w->destinationY=t->y;*moving=1;}
        w->shipOrder=9;w->direction=w->previousDirection;w->targetWalkerId=(int16_t)target;
        WalkerDetachSlotLink(c->walkers,c->routeOwners,id);return;
    }
    int32_t target=w->targetWalkerId;WalkerRecord *t=c->walkers+target;
    int32_t dx=Distance(w->x,t->x),dy=Distance(w->y,t->y);*c->distanceDx=dx;*c->distanceDy=dy;
    int inRange=(dx>dy?dx:dy)<c->properties[w->type].missileRange;
    uint8_t attack=0;
    if(inRange){uint8_t ticks=(uint8_t)(w->attackTimer+1u);w->attackTimer=ticks;
        if(ticks>c->properties[w->type].missileDelay){w->attackTimer=0;attack=(uint8_t)(target!=0);}}
    w->attackImageOffset=attack;
    if(w->attackImageOffset){if(w->attackImageOffset==1)(void)WalkerProjectileCreate(c->projectiles,id,w->x,w->y,t->x,t->y,Spear);
        ++w->attackImageOffset;if(w->attackImageOffset>100)w->attackImageOffset=0;}
    if(GroundTroop(c->walkers[w->targetWalkerId].type)){if(inRange)*moving=0;}else c->ramLive(id,moving);
    w->waitTicks=(int16_t)((uint16_t)w->waitTicks+1u);
    if(w->direction==WalkerDirectionArrived||w->waitTicks>=50){w->waitTicks=0;w->shipOrder=0x10;WalkerDetachSlotLink(c->walkers,c->routeOwners,id);}
}
