#include "walker/ServiceRoamLive.h"
#include "walker/WalkerMotionIds.h"
#include <stddef.h>
_Static_assert(offsetof(WalkerQueryRecord,roamChoseDestination)==0x46,"roam flags");
static int32_t NextCounter(int32_t n) {return (int32_t)((uint32_t)n+1u);}
static void Rotate(WalkerQueryRecord *w) {
    int8_t d=(int8_t)(w->direction+w->roamTurnDirection);
    w->direction=(uint8_t)(d>6?WalkerDirectionTop:d<0?WalkerDirectionLeft:d);
}
void WalkerServiceRoamLive(const ServiceRoamContext *c,int32_t id,int32_t steps) {
    WalkerQueryRecord *w=&c->walkers[id];
    int32_t counter=0;
    if(!w->roamChoseDestination) {
        *c->movementScratch=1;
        WalkerSpeedScheduleLive(c->speed,*c->currentWalker,(uint32_t)c->properties[w->type].speed);
        if(w->direction==WalkerDirectionArrived) {w->roamChoseDestination=1;w->roamLength=0;}
        else if(w->direction==WalkerDirectionReroute || w->direction==WalkerDirectionLost) w->roamChoseDestination=1;
        if(!w->roamChoseDestination) return;
        w->roamTicksUntilTurn=100;w->direction=w->previousDirection;
    }
    /* Native EBX persists across all movement ticks, not just one intersection. */
    while(steps>0) {
        --steps;
        w->progressOnTile=(int8_t)((uint8_t)w->progressOnTile+1u);
        if(w->progressOnTile>=15) {
            w->progressOnTile=15;
            int32_t reverse=((int8_t)w->previousDirection+4)%8;
            ++w->roamRandomCounter;
            if(c->prepareEax(c->userData,id,0)) return;
            int32_t count=(int32_t)WalkerServiceChoicesLive(c->choices,w->gridOffset,(uint32_t)id);
            if(count<=0) {
                WalkerQueryRecord *cur=&c->walkers[*c->currentWalker];cur->roamLength=cur->maxRoamLength;return;
            }
            const uint32_t *q=c->choices->choices;
            if(count==1) {
                w->direction=(uint8_t)((uint32_t)counter*2u);
                /* Original reads signed direction index; valid engine state must
                 * keep the resulting lookup inside the native backing region. */
                while(!q[(int8_t)w->direction]) {
                    int32_t old=counter;counter=NextCounter(counter);
                    if(old>=4) break;
                    w->direction=(uint8_t)((uint32_t)counter*2u);
                }
            } else {
                int search=1;
                if(count==2) {
                    if(w->roamTicksUntilTurn==255) {WalkerChooseRoadTurn(c->roadTurn,id);reverse=-1;}
                } else {
                    w->direction=(uint8_t)((c->tileRandom[w->gridOffset]+w->roamRandomCounter)&6u);
                    if(q[(int8_t)w->direction] && (int8_t)w->direction!=reverse) search=0;
                    else {
                        --w->roamTicksUntilTurn;
                        if((int8_t)w->roamTicksUntilTurn<=0) {WalkerChooseRoadTurn(c->roadTurn,id);reverse=-1;}
                    }
                }
                if(search) {
                    while(!q[(int8_t)w->direction] || (int8_t)w->direction==reverse) {
                        Rotate(w);int32_t old=counter;counter=NextCounter(counter);if(old>=4) break;
                    }
                }
            }
            w->routeProgress=(int16_t)((uint16_t)w->routeProgress+1u);
            w->previousDirection=w->direction;w->progressOnTile=0;
        }
        WalkerMovementAdvanceTick(c->movement,id);
        if(w->progressOnTile==8) WalkerMoveToNextTile(c->motion,id);
    }
}
