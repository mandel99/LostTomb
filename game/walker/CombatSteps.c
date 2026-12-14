#include "walker/CombatSteps.h"
#include "walker/WalkerActionIds.h"
#include "map/TerrainQueries.h"
#include "core/StaticObjects.h"
#include "walker/WalkerTypeIds.h"
#include "military/FormationIds.h"
#include "walker/WalkerStateIds.h"

_Static_assert(sizeof(WalkerMovementRecord)==sizeof(WalkerQueryRecord),"same native stride");
_Static_assert(offsetof(WalkerMovementRecord,movementX)+8==offsetof(WalkerQueryRecord,crossCountryX),"shifted movement view");
_Static_assert(offsetof(WalkerMovementRecord,movementTick)+8==offsetof(WalkerQueryRecord,progressOnTile),"actual tick BYTE");
_Static_assert(offsetof(FormationCountRecord,fields.ready)==0x5a,"formation ready WORD");

/* Existing whole3F00 C consumes the BCD600 view, eight bytes after query base. */
static void MovementTick(WalkerQueryRecord *walkers,int32_t id)
{
    WalkerMovementAdvanceTick(
        (WalkerMovementRecord *)((uint8_t *)walkers+8),id);
}

/* Complete current/old RestoreActorFollowChainSteps algorithm. */
void WalkerFollowChainSteps(const WalkerMotionContext *c,
    int32_t id,int32_t predecessorId,int32_t steps)
{
    WalkerQueryRecord *a=&c->tileChain->walkers[id],*p=&c->tileChain->walkers[predecessorId];
    if(a->x==a->sourceX){if(a->y==a->sourceY)a->isGhost=1;}
    while(steps>0){
        --steps;
        const uint8_t timer=(uint8_t)((uint8_t)a->progressOnTile+1u);
        a->progressOnTile=(int8_t)timer;
        if((int8_t)timer>=15){
            a->progressOnTile=15;
            const uint8_t direction=(uint8_t)MapGeneralDirection(a->x,a->y,p->previousX,p->previousY);
            a->direction=direction;
            if((int8_t)direction>=8)return;
            a->previousDirection=direction;a->progressOnTile=0;
        }
        MovementTick(c->tileChain->walkers,id);
        if(a->progressOnTile==8)WalkerMoveToNextTile(c,id);
    }
}

/* Whole current/old mixed Unit01414 melee C; preserve wrapped DWORD math. */
void WalkerMeleeTick(const WalkerMeleeContext *context,int32_t id)
{
    const WalkerContactContext *c=context->contact;
    WalkerQueryRecord *a=&c->walkers[id],*t;
    const int32_t formation=a->formationId60;
    int32_t target,targetFormation,attack,defense,bonus,limit,damage,kind,count;
    uint8_t mode,tick,total;
    int16_t first;
    if(a->progressOnTile<=5){
        a->progressOnTile=(int8_t)((uint8_t)a->progressOnTile+1u);
        MovementTick(c->walkers,id);
    }
    mode=a->combatFlag08b;
    if(!mode){WalkerCombatResumeActivityAfterAttack(c->walkers,context->slotWalkers,id);return;}
    target=a->combatValue090;t=&c->walkers[target];
    if(mode==1){
        if(t->state!=WalkerStateAlive||t->actionState==WalkerActionDying){WalkerCombatResumeActivityAfterAttack(c->walkers,context->slotWalkers,id);return;}
    }else if(mode==2&&(t->state!=WalkerStateAlive||t->actionState==WalkerActionDying)){
        first=a->combatValue08c;
        if(target==first)a->combatValue090=a->combatValue08e;
        else if(target==a->combatValue08e)a->combatValue090=first;
        target=a->combatValue090;t=&c->walkers[target];
        if(t->state!=WalkerStateAlive||t->actionState==WalkerActionDying){WalkerCombatResumeActivityAfterAttack(c->walkers,context->slotWalkers,id);return;}
        a->combatFlag08b=1;a->combatValue08c=(int16_t)target;a->combatValue08e=0;
    }
    tick=(uint8_t)(a->combatDelay+1u);a->combatDelay=tick;
    if(tick<24)return;
    target=a->combatValue090;t=&c->walkers[target];targetFormation=t->formationId60;
    kind=c->properties[t->type].category;a->combatDelay=(uint8_t)(kind==Immigrant||kind==4?12:0);
    NativeLegionRecord *af=&c->formations[formation],*tf;
    bonus=(uint32_t)t->owner==(uint32_t)*c->currentPlayer?((int32_t)af->strength+10)/20:0;
    attack=c->properties[a->type].attack;
    defense=(int32_t)((uint32_t)c->properties[t->type].defense+(uint32_t)bonus);
    if(defense>=20)defense=20;
    if(t->combatValue090!=id&&DirectionIsSameOrAdjacent((int8_t)a->direction,(int8_t)t->direction)){
        kind=af->strengthClass;
        if(kind==Infantry||kind==Charioteer){
            attack=(int32_t)((uint32_t)attack+4u);
            /* Native event141 reaches the genuine47D350 zero-return body. */
            (void)NativeReturnZero0047d350();
        }
    }
    if(c->formationCounts->formations[formation].fields.ready){
        kind=af->strengthClass;
        if(kind==Infantry){
            if(DirectionIsSameOrAdjacent((int8_t)a->direction,af->direction)){
                count=af->movementMode;
                if(count>FormationLayoutColumn){if(count<=FormationLayoutTightLineTurned)attack=(int32_t)((uint32_t)attack+4u);else if(count==FormationLayoutMopUp)attack=(int32_t)((uint32_t)attack+2u);}
            }
        }else if(kind==Archer||kind==Charioteer){
            if(DirectionIsSameOrAdjacent((int8_t)a->direction,af->direction)&&af->movementMode==FormationLayoutMopUp)
                attack=(int32_t)((uint32_t)attack+2u);
        }
    }
    tf=&c->formations[targetFormation];
    if(c->formationCounts->formations[targetFormation].fields.ready){
        kind=tf->strengthClass;
        if(kind==Infantry){
            if(DirectionIsSameOrAdjacent((int8_t)t->direction,tf->direction)){
                count=tf->movementMode;
                if(count>FormationLayoutColumn){if(count<=FormationLayoutTightLineTurned)defense=(int32_t)((uint32_t)defense+4u);else if(count==FormationLayoutMopUp)defense=(int32_t)((uint32_t)defense-2u);}
            }else defense=(int32_t)((uint32_t)defense-4u);
        }else if(kind==Archer||kind==Charioteer){
            if(DirectionIsSameOrAdjacent((int8_t)t->direction,tf->direction)){
                if(tf->movementMode==FormationLayoutMopUp)defense=(int32_t)((uint32_t)defense-2u);
            }else defense=(int32_t)((uint32_t)defense-4u);
        }
    }
    if(af->strengthClass==KingdomSoldier&&DirectionIsSameOrAdjacent((int8_t)a->direction,af->direction)){
        count=af->movementMode;if(count>FormationLayoutColumn&&count<=FormationLayoutTightLineTurned)attack=(int32_t)((uint32_t)attack+4u);
    }
    if(tf->strengthClass==KingdomSoldier&&DirectionIsSameOrAdjacent((int8_t)t->direction,tf->direction)){
        count=tf->movementMode;if(count>FormationLayoutColumn&&count<=FormationLayoutTightLineTurned)defense=(int32_t)((uint32_t)defense+4u);
    }
    limit=c->properties[t->type].maximumDamage;
    if(defense<0)defense=0;if(defense>20)defense=20;
    damage=attack?(int32_t)((20u-(uint32_t)defense)*(uint32_t)attack)/20:0;
    if(damage<0)damage=0;
    total=(uint8_t)(t->damage+(uint8_t)damage);t->damage=total;
    if((int32_t)total<=limit){WalkerCombatSound(c->sound,id);return;}
    if(!(uint8_t)WalkerTypeIsDangerousAnimal(t->type)&&
       !(uint8_t)WalkerTypeIsHerdAnimal(t->type)&&t->type!=Criminal&&
       (uint32_t)a->owner==(uint32_t)*c->currentPlayer){
        bonus=(int32_t)af->strength+1;if(bonus>=100)bonus=100;af->strength=(int16_t)bonus;
    }
    t->actionState=WalkerActionDying;t->waitTicks=0;
    WalkerKindSound(c,target);FormationContactLoss(c,targetFormation);
}
