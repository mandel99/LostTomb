#include "pharaoh/walker/ranged_attack_live.h"
#include "pharaoh/ui/unit_command_ui.h"
void pharaoh_walker_ranged_attack_live(const PharaohRangedAttackLive *c,int32_t id){
    PharaohWalkerQueryRecord *w=c->walkers+id;
    w->reserved_06b=(uint8_t)(w->reserved_06b+1u);
    if((int32_t)w->reserved_06b>c->properties[w->type].missile_delay){
        w->reserved_06b=0;
        if(c->find_target(id,c->properties[w->type].missile_range)){
            int32_t y=*c->target_y,x=*c->target_x;
            w->combat_delay=1;
            PharaohUnitDirectionResult result=pharaoh_unit_target_direction(w->x,w->y,x,y);
            if(result.status!=PHARAOH_PERCENTAGE_SCALE_VALUE){c->divide_fault();return;}
            w->direction=result.direction;
        }else w->combat_delay=0;
    }
    if(w->combat_delay){
        if(w->combat_delay==1)pharaoh_walker_projectile_create(c->projectiles,id,w->x,w->y,*c->target_x,*c->target_y,0x47);
        w->combat_delay=(uint8_t)(w->combat_delay+1u);
        if(w->combat_delay>100)w->combat_delay=0;
    }
}
