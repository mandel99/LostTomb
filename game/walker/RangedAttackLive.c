#include "walker/RangedAttackLive.h"
#include "ui/UnitCommandUi.h"
#include "walker/WalkerTypeIds.h"
void WalkerRangedAttackLive(const RangedAttackLive *c,int32_t id){
    WalkerQueryRecord *w=c->walkers+id;
    w->reserved06b=(uint8_t)(w->reserved06b+1u);
    if((int32_t)w->reserved06b>c->properties[w->type].missileDelay){
        w->reserved06b=0;
        if(c->findTarget(id,c->properties[w->type].missileRange)){
            int32_t y=*c->targetY,x=*c->targetX;
            w->combatDelay=1;
            UnitDirectionResult result=UnitTargetDirection(w->x,w->y,x,y);
            if(result.status!=PercentageScaleValue){c->divideFault();return;}
            w->direction=result.direction;
        }else w->combatDelay=0;
    }
    if(w->combatDelay){
        if(w->combatDelay==1)WalkerProjectileCreate(c->projectiles,id,w->x,w->y,*c->targetX,*c->targetY,Spear);
        w->combatDelay=(uint8_t)(w->combatDelay+1u);
        if(w->combatDelay>100)w->combatDelay=0;
    }
}
