#include "walker/UpdateCycleLive.h"
#include "scenario/PlayerRecord.h"
#include <stddef.h>
#include <string.h>
#include "walker/WalkerStateIds.h"
_Static_assert(sizeof(WalkerQueryRecord)==0x184,"walker stride");
_Static_assert(offsetof(WalkerQueryRecord,targetedByWalkerId)==0x84,"target offset");
_Static_assert(offsetof(WalkerQueryRecord,targetWalkerId)==0x82,"reciprocal target offset");
_Static_assert(offsetof(WalkerQueryRecord,progressOnTile)==0x39,"progress offset");
/* 0x00489B70 */
void WalkerUpdateCycleLive(const WalkerUpdateCycleLiveState *c)
{
    ScenarioPlayerRuntime *p=(ScenarioPlayerRuntime *)(void *)c->players+*c->currentPlayer;
    p->enemyPresenceTicks=0; p->rioters=0; p->attackingNatives=0;
    p->animalCount=0; p->kingdomSoldiersPresent=0; p->soldiers=0; p->unusedWalkerCycleCount=0;
    const int32_t counter=p->lawBreach;
    *c->activeCount=0;
    if (counter>0) p->lawBreach=counter-1;
    *c->currentWalker=1;
    do {
        int32_t id=*c->currentWalker;
        WalkerQueryRecord *w=&c->walkers[id];
        if (w->state) {
            const int16_t target=w->targetedByWalkerId;
            if (target) {
                if (c->walkers[target].state!=WalkerStateAlive) w->targetedByWalkerId=0;
                if (c->walkers[target].targetWalkerId!=id) w->targetedByWalkerId=0;
            }
            ++*c->activeCount;
            WalkerActionProfileBegin(c->profile,w->type);
            c->actions[c->walkers[*c->currentWalker].type](c->user);
            WalkerActionProfileEnd(c->profile);
            if (c->walkers[*c->currentWalker].state==WalkerStateDead) WalkerDelete(c->lifecycle,*c->currentWalker);
        }
        *c->currentWalker=(int32_t)((uint32_t)*c->currentWalker+1u);
    } while (*c->currentWalker<2000);
}
/* 0x004B27E0 */
void WalkerRouteTicksLive(const WalkerRouteTickLive *c,int32_t id,int32_t ticks)
{
    if (ticks<=0) { *c->movementScratch=0; return; }
    WalkerQueryRecord *w=&c->walkers[id];
    while (ticks>0) {
        --ticks;
        w->progressOnTile=(int8_t)((uint8_t)w->progressOnTile+1u);
        if (w->progressOnTile>=15) {
            c->prepare(c->user,id,0);
            w->progressOnTile=15;
            if (w->slotLinkId<=0) c->routeStart(c->user,id);
            c->routeStep(c->user,id);
            c->routeDirection(c->user,id);
            if ((int8_t)w->direction>=8) break;
            w->routeProgress=(int16_t)((uint16_t)w->routeProgress+1u);
            w->previousDirection=w->direction;
            w->progressOnTile=0;
        }
        if (w->progressOnTile==8) WalkerMoveToNextTile(c->motion,id);
        WalkerMovementAdvanceTick(c->movement,id);
    }
    *c->movementScratch=0;
}
