#include "walker/CombatSteps.h"
#include "walker/WalkerActionIds.h"
#include "map/TerrainQueries.h"
#include "core/StaticObjects.h"
#include "walker/WalkerTypeIds.h"
#include "military/FormationIds.h"
#include "walker/WalkerStateIds.h"
#include "walker/WalkerRecord.h"
#include "military/FormationRecord.h"


/* Complete current/old RestoreActorFollowChainSteps algorithm. */
void WalkerFollowChainSteps(const WalkerMotionContext *c,
    int32_t id,int32_t predecessorId,int32_t steps)
{
    WalkerRecord *a=&c->tileChain->walkers[id],*p=&c->tileChain->walkers[predecessorId];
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
        WalkerMovementAdvanceTick(c->tileChain->walkers,id);
        if(a->progressOnTile==8)WalkerMoveToNextTile(c,id);
    }
}

/* Whole current/old mixed Unit01414 melee C; preserve wrapped DWORD math.
   The facing checks read the walkers' attack directions, as 0x004B17D0 does. */
void WalkerMeleeTick(const WalkerMeleeContext *context,int32_t id)
{
    const WalkerContactContext *c=context->contact;
    WalkerRecord *a=&c->walkers[id],*t;
    const int32_t formation=a->formationIndex;
    int32_t target,targetFormation,attack,defense,bonus,limit,damage,kind,count;
    uint8_t mode,tick,total;
    int16_t first;
    if(a->progressOnTile<=5){
        a->progressOnTile=(int8_t)((uint8_t)a->progressOnTile+1u);
        WalkerMovementAdvanceTick(c->walkers,id);
    }
    mode=a->attackerCount;
    if(!mode){WalkerCombatResumeActivityAfterAttack(c->walkers,context->slotWalkers,id);return;}
    target=a->opponentId;t=&c->walkers[target];
    if(mode==1){
        if(t->state!=WalkerStateAlive||t->actionState==WalkerActionDying){WalkerCombatResumeActivityAfterAttack(c->walkers,context->slotWalkers,id);return;}
    }else if(mode==2&&(t->state!=WalkerStateAlive||t->actionState==WalkerActionDying)){
        first=a->firstAttackerId;
        if(target==first)a->opponentId=a->secondAttackerId;
        else if(target==a->secondAttackerId)a->opponentId=first;
        target=a->opponentId;t=&c->walkers[target];
        if(t->state!=WalkerStateAlive||t->actionState==WalkerActionDying){WalkerCombatResumeActivityAfterAttack(c->walkers,context->slotWalkers,id);return;}
        a->attackerCount=1;a->firstAttackerId=(int16_t)target;a->secondAttackerId=0;
    }
    tick=(uint8_t)(a->combatDelay+1u);a->combatDelay=tick;
    if(tick<24)return;
    target=a->opponentId;t=&c->walkers[target];targetFormation=t->formationIndex;
    kind=c->properties[t->type].category;a->combatDelay=(uint8_t)(kind==WalkerCategoryCitizen||kind==WalkerCategoryCriminal?12:0);
    FormationRecord *af=&c->formations[formation],*tf;
    bonus=(uint32_t)t->owner==(uint32_t)*c->currentPlayer?((int32_t)af->strength+10)/20:0;
    attack=c->properties[a->type].attack;
    defense=(int32_t)((uint32_t)c->properties[t->type].defense+(uint32_t)bonus);
    if(defense>=20)defense=20;
    if(t->opponentId!=id&&DirectionIsSameOrAdjacent((int8_t)a->attackDirection,(int8_t)t->attackDirection)){
        kind=af->walkerType;
        if(kind==Infantry||kind==Charioteer){
            attack=(int32_t)((uint32_t)attack+4u);
            /* Native event141 reaches the genuine47D350 zero-return body. */
            (void)NativeReturnZero();
        }
    }
    if(c->formationCounts->formations[formation].allMembersInPlace){
        kind=af->walkerType;
        if(kind==Infantry){
            if(DirectionIsSameOrAdjacent((int8_t)a->attackDirection,af->direction)){
                count=af->layout;
                if(count>FormationLayoutColumn){if(count<=FormationLayoutTightLineTurned)attack=(int32_t)((uint32_t)attack+4u);else if(count==FormationLayoutMopUp)attack=(int32_t)((uint32_t)attack+2u);}
            }
        }else if(kind==Archer||kind==Charioteer){
            if(DirectionIsSameOrAdjacent((int8_t)a->attackDirection,af->direction)&&af->layout==FormationLayoutMopUp)
                attack=(int32_t)((uint32_t)attack+2u);
        }
    }
    tf=&c->formations[targetFormation];
    if(c->formationCounts->formations[targetFormation].allMembersInPlace){
        kind=tf->walkerType;
        if(kind==Infantry){
            if(DirectionIsSameOrAdjacent((int8_t)t->attackDirection,tf->direction)){
                count=tf->layout;
                if(count>FormationLayoutColumn){if(count<=FormationLayoutTightLineTurned)defense=(int32_t)((uint32_t)defense+4u);else if(count==FormationLayoutMopUp)defense=(int32_t)((uint32_t)defense-2u);}
            }else defense=(int32_t)((uint32_t)defense-4u);
        }else if(kind==Archer||kind==Charioteer){
            if(DirectionIsSameOrAdjacent((int8_t)t->attackDirection,tf->direction)){
                if(tf->layout==FormationLayoutMopUp)defense=(int32_t)((uint32_t)defense-2u);
            }else defense=(int32_t)((uint32_t)defense-4u);
        }
    }
    if(af->walkerType==KingdomSoldier&&DirectionIsSameOrAdjacent((int8_t)a->attackDirection,af->direction)){
        count=af->layout;if(count>FormationLayoutColumn&&count<=FormationLayoutTightLineTurned)attack=(int32_t)((uint32_t)attack+4u);
    }
    if(tf->walkerType==KingdomSoldier&&DirectionIsSameOrAdjacent((int8_t)t->attackDirection,tf->direction)){
        count=tf->layout;if(count>FormationLayoutColumn&&count<=FormationLayoutTightLineTurned)defense=(int32_t)((uint32_t)defense+4u);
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
