#include "walker/SoldierTickLive.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerTypeIds.h"
#include "core/StaticObjects.h"
#include "map/TerrainQueries.h"
#include "walker/WalkerStateIds.h"
#include "walker/TerrainUsageIds.h"

#define FIELD(T,F,N) _Static_assert(offsetof(T,F)==(N), #F " native offset")
_Static_assert(sizeof(SoldierTickPlayer)==0x49d8,"player stride");
FIELD(SoldierTickPlayer,soldierTicks,0x4634);
FIELD(SoldierTickPlayer,soundTimerA,0x467f);
FIELD(SoldierTickPlayer,soundTimerB,0x4680);
_Static_assert(sizeof(SoldierTickProperty)==0x38,"property stride");
_Static_assert(sizeof(SoldierLayoutSpot)==8,"layout stride");
FIELD(SoldierLayoutSpot,y,4);
_Static_assert(sizeof(NativeLegionRecord)==0x90,"formation stride");
FIELD(NativeLegionRecord,movementMode,0x2a);
FIELD(NativeLegionRecord,destinationX,0x3a);
FIELD(NativeLegionRecord,destinationY,0x3c);
FIELD(NativeLegionRecord,destinationBuildingId,0x3e);
FIELD(NativeLegionRecord,recentFight,0x50);
FIELD(NativeLegionRecord,missileFired,0x5c);
_Static_assert(sizeof(WalkerQueryRecord)==0x184,"walker stride");
FIELD(WalkerQueryRecord,shipLandingX,0x30);
FIELD(WalkerQueryRecord,shipLandingY,0x32);
FIELD(WalkerQueryRecord,waitTicks,0x36);
FIELD(WalkerQueryRecord,formationIndex,0x60);
FIELD(WalkerQueryRecord,indexInFormation,0x62);
FIELD(WalkerQueryRecord,isGhost,0x65);
FIELD(WalkerQueryRecord,combatDelay,0x6a);
FIELD(WalkerQueryRecord,attackTimer,0x6b);
FIELD(WalkerQueryRecord,targetWalkerId,0x82);
FIELD(WalkerQueryRecord,targetedByWalkerId,0x84);
FIELD(WalkerQueryRecord,createdSequence,0x86);
FIELD(WalkerQueryRecord,targetWalkerCreatedSequence,0x88);
#undef FIELD

/* x86 low word conversion, independent of signed narrowing implementation. */
static int16_t Word(int32_t n) {
    uint16_t u=(uint16_t)n;
    return (int16_t)(u<=32767u ? (int32_t)u : (int32_t)u-65536);
}
static WalkerQueryRecord *Current(SoldierTickContext *c) {
    return &c->walkers[*c->currentWalker];
}
static void Detach(SoldierTickContext *c,int32_t id) {
    WalkerDetachSlotLink(c->walkers,c->slotWalkers,id);
}
static uint8_t RouteDirection(const WalkerQueryRecord *w) {
    return (uint8_t)MapGeneralDirection(w->x,w->y,w->destinationX,w->destinationY);
}
static void FormationDestination(WalkerQueryRecord *w,const NativeLegionRecord *f) {
    w->destinationX=Word((int32_t)f->destinationX+w->shipLandingX);
    w->destinationY=Word((int32_t)f->destinationY+w->shipLandingY);
}
static void RangedTick(SoldierTickContext *c,NativeLegionRecord *f,int32_t id) {
    WalkerQueryRecord *w=&c->walkers[id];
    switch(w->type) {
        case EnemyArcher: case EnemyArcher46: case EnemyArcher51: case EnemyArcher52: case EgyptianArcher: break;
        default: return;
    }
    ++w->attackTimer;
    if ((int32_t)w->attackTimer > c->properties[w->type].searchInterval) {
        w->attackTimer=0;
        int32_t found=c->findRangedTarget(c->user,id,c->properties[w->type].searchRadius);
        id=*c->currentWalker;
        w=&c->walkers[id];
        if (found) {
            int32_t x=*c->targetX;
            w->combatDelay=1;
            int32_t y=*c->targetY;
            /* Native stores AL into the pre-call record even if current id changes. */
            uint8_t d=c->targetDirection(c->user,w->x,w->y,x,y);
            id=*c->currentWalker;
            w->direction=d;
        } else w->combatDelay=0;
    }
    if (!w->combatDelay) return;
    if (w->combatDelay==1) {
        (void)WalkerProjectileCreate(c->projectiles,id,w->x,w->y,*c->targetX,*c->targetY,Spear);
        id=*c->currentWalker;
        f->missileFired=6;
    }
    w=&c->walkers[id];
    ++w->combatDelay;
    if (w->combatDelay>100) w->combatDelay=0;
}

/* 0x004991A0: soldier action update; native void interface. */
void SoldierTickLive(SoldierTickContext *c) {
    int32_t id=*c->currentWalker;
    WalkerQueryRecord *w=&c->walkers[id];
    uint8_t type=w->type;
    int32_t formationId=w->formationIndex;
    w->terrainUsage=TerrainUsageAttack;
    SoldierTickPlayer *player=&c->players[*c->currentPlayer];
    uint32_t speed=c->properties[type].speed;
    ++player->soldierTicks;
    NativeLegionRecord *f=&c->formations[formationId];
    int32_t base=(int32_t)f->movementMode*16;
    w->shipLandingX=Word(c->layout[base+w->indexInFormation].x);
    w->shipLandingY=Word(c->layout[base+w->indexInFormation].y);
    switch(w->actionState) {
    case WalkerActionFighting: WalkerMeleeTick(c->melee,id); return;
    case WalkerActionDying: WalkerWaitTick(c->walkers,id); return;
    case EnemyActionHolding: w->waitTicks=0; return;
    case EnemyActionRegrouping:
        WalkerRefreshTileOrdinal(c->tileChain,id);
        id=*c->currentWalker;
        c->walkers[id].animationFrame=0;
        Detach(c,id);
        id=*c->currentWalker; w=&c->walkers[id];
        w->waitTicks=Word((int32_t)w->waitTicks-1);
        if(w->waitTicks<=0) {
            w->waitTicks=50;
            if(w->isGhost && !w->indexInFormation) {
                /* 0047D350 is XOR EAX,EAX; RET in this exact GOG binary.
                   Native arguments are unused, including all three sound paths. */
                (void)NativeReturnZero();
                id=*c->currentWalker;
            }
            w=&c->walkers[id];
            int16_t recent=f->recentFight;
            w->isGhost=0;
            if(recent) w->actionState=EnemyActionAttacking;
            else {
                FormationDestination(w,f);
                uint8_t d=RouteDirection(w);
                id=*c->currentWalker;
                if(d<8) c->walkers[id].actionState=EnemyActionMarching;
            }
        }
        RangedTick(c,f,id);
        return;
    case EnemyActionRetreating:
        w->destinationX=w->sourceX;
        w->destinationY=w->sourceY;
        c->move(c->user,id,speed);
        w=Current(c);
        if(w->direction>=8 && w->direction<=10) w->state=WalkerStateDead;
        return;
    case EnemyActionStanding: WalkerRefreshTileOrdinal(c->tileChain,id); return;
    case EnemyActionMarching:
        w->waitTicks=Word((int32_t)w->waitTicks-1);
        if(w->waitTicks<=0) {
            w->waitTicks=50;
            if(w->destinationX!=(int32_t)f->destinationX+w->shipLandingX ||
               w->destinationY!=(int32_t)f->destinationY+w->shipLandingY) {
                FormationDestination(w,f);
                uint8_t d=RouteDirection(w);
                id=*c->currentWalker; w=&c->walkers[id];
                if(d==8) {w->actionState=EnemyActionRegrouping; return;}
                w->entertainmentBuildingId=f->destinationBuildingId;
                Detach(c,id);
                id=*c->currentWalker;
            }
        }
        c->move(c->user,id,speed);
        w=Current(c);
        if(w->direction>=8 && w->direction<=10) w->actionState=EnemyActionRegrouping;
        return;
    case EnemyActionAttacking: {
        if(!f->recentFight) w->actionState=EnemyActionRegrouping;
        if(w->type!=EnemyArcher46 && w->type!=Enemy47) {
            uint8_t *timer=(w->type==EnemyArcher52 || w->type==Enemy48) ? &player->soundTimerB : &player->soundTimerA;
            --*timer;
            if(*timer==0 || *timer>=128) {
                *timer=200;
                (void)NativeReturnZero();
                id=*c->currentWalker;
            }
        }
        w=&c->walkers[id];
        int32_t target=w->targetWalkerId;
        if(c->walkers[target].state!=WalkerStateAlive) {w->targetWalkerId=0; target=0;}
        if(c->walkers[target].actionState==WalkerActionDying || target<=0) {
            if(c->walkers[target].actionState==WalkerActionDying) w->targetWalkerId=0;
            target=WalkerFindNearestUnassignedSoldier(c->walkers,w->x,w->y,c->bestDistance,c->distanceDx,c->distanceDy);
            if(target!=0) {
                id=*c->currentWalker; w=&c->walkers[id];
                WalkerQueryRecord *t=&c->walkers[target];
                w->destinationX=t->x;
                w->destinationY=t->y;
                w->targetWalkerId=Word(target);
                t->targetedByWalkerId=Word(id);
                w->targetWalkerCreatedSequence=t->createdSequence;
                Detach(c,id);
            }
            if(target<=0) {
                w=Current(c); w->actionState=EnemyActionRegrouping; w->waitTicks=50;
                return;
            }
            id=*c->currentWalker;
        }
        c->move(c->user,id,speed);
        id=*c->currentWalker; w=&c->walkers[id];
        if(w->direction==WalkerDirectionReroute || w->direction==WalkerDirectionLost) {
            w->actionState=EnemyActionRegrouping; w->targetWalkerId=0;
        } else if(w->direction==WalkerDirectionArrived) {
            target=w->targetWalkerId;
            w->destinationX=c->walkers[target].x;
            w->destinationY=c->walkers[target].y;
            Detach(c,id);
        }
        return;
    }
    case EnemyActionIdle: return;
    default: w->actionState=EnemyActionRegrouping; return;
    }
}
