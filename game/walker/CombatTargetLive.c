#include "walker/CombatTargetLive.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include <stddef.h>
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(WalkerQueryRecord,transportState130)==0x130,"target priority byte");
static int32_t AbsDiff(int32_t a,int32_t b) {return a>b?a-b:b-a;}
int32_t WalkerCombatTargetLive(const CombatTargetContext *c,int32_t id,int32_t limit) {
    const WalkerQueryRecord *source=&c->walkers[id];
    int32_t x=source->x,y=source->y,formation=source->formationId60;
    int32_t best=0,priority=0;
    *c->distanceLimit=limit;
    for(int32_t i=1;i<2000;i++) {
        const WalkerQueryRecord *w=&c->walkers[i];
        if(w->state!=WalkerStateAlive || w->actionState==WalkerActionDying) continue;
        uint8_t t=w->type;
        if(t!=0x5c && t!=0x65 && t!=0x5d && t!=0x64) {
            int32_t target=c->formations[formation].targetFormationId;
            if(target>0 && w->formationId60!=target) continue;
        }
        int32_t p;
        /* Native jump table at 00499DF0, byte dispatch at 00499E04. */
        switch(t) {
        case 0x2b:case 0x2c:case 0x2d:case 0x36:case 0x37:case 0x38:case 0x63:p=50;break;
        case 0x52:case 0x53:case 0x54:case 0x66:case 0x67:case 0x68:case 0x6d:p=10;break;
        case 0x5c:case 0x65:p=w->transportState130?40:20;break;
        case 0x5d:case 0x64:p=30;break;
        default:continue;
        }
        int32_t dx=AbsDiff(x,w->x),dy=AbsDiff(y,w->y);
        *c->distanceDx=dx;*c->distanceDy=dy;
        int32_t d=dx>dy?dx:dy;
        if(p>priority && d<*c->distanceLimit && (source->actionState==SoldierActionAttacking || WalkerProjectilePathClear(c->projectile,x,y,w->x,w->y))) {
            best=i;priority=p;*c->distanceLimit=d;
        }
    }
    if(best) {*c->resultY=c->walkers[best].y;*c->resultX=c->walkers[best].x;}
    return best;
}
