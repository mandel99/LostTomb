#include "pharaoh/walker/combat_target_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include <stddef.h>
#include "pharaoh/walker/walker_state_ids.h"
_Static_assert(offsetof(PharaohWalkerQueryRecord,transport_state_130)==0x130,"target priority byte");
static int32_t abs_diff(int32_t a,int32_t b) {return a>b?a-b:b-a;}
int32_t pharaoh_walker_combat_target_live(const PharaohCombatTargetContext *c,int32_t id,int32_t limit) {
    const PharaohWalkerQueryRecord *source=&c->walkers[id];
    int32_t x=source->x,y=source->y,formation=source->formation_id_60;
    int32_t best=0,priority=0;
    *c->distance_limit=limit;
    for(int32_t i=1;i<2000;i++) {
        const PharaohWalkerQueryRecord *w=&c->walkers[i];
        if(w->state!=WalkerStateAlive || w->action_state==WalkerActionDying) continue;
        uint8_t t=w->type;
        if(t!=0x5c && t!=0x65 && t!=0x5d && t!=0x64) {
            int32_t target=c->formations[formation].target_formation_id;
            if(target>0 && w->formation_id_60!=target) continue;
        }
        int32_t p;
        /* Native jump table at 00499DF0, byte dispatch at 00499E04. */
        switch(t) {
        case 0x2b:case 0x2c:case 0x2d:case 0x36:case 0x37:case 0x38:case 0x63:p=50;break;
        case 0x52:case 0x53:case 0x54:case 0x66:case 0x67:case 0x68:case 0x6d:p=10;break;
        case 0x5c:case 0x65:p=w->transport_state_130?40:20;break;
        case 0x5d:case 0x64:p=30;break;
        default:continue;
        }
        int32_t dx=abs_diff(x,w->x),dy=abs_diff(y,w->y);
        *c->distance_dx=dx;*c->distance_dy=dy;
        int32_t d=dx>dy?dx:dy;
        if(p>priority && d<*c->distance_limit && (source->action_state==SoldierActionAttacking || pharaoh_walker_projectile_path_clear(c->projectile,x,y,w->x,w->y))) {
            best=i;priority=p;*c->distance_limit=d;
        }
    }
    if(best) {*c->result_y=c->walkers[best].y;*c->result_x=c->walkers[best].x;}
    return best;
}
