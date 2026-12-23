#include "religion/GodIds.h"
#include "walker/Contact.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include "commerce/ResourceIds.h"
#include "walker/WalkerTypeIds.h"
#include "core/PercentageScale.h"
#include "map/TerrainQueries.h"
#include "walker/WalkerStateIds.h"
#include "scenario/PlayerRecord.h"

_Static_assert(offsetof(WalkerRecord,marchTilesMoved)==0x134,"contact counter");
_Static_assert(sizeof(WalkerTypeProperties)==56,"native model stride");

static int32_t RandomCue(uint32_t sample,uint32_t shift,int32_t first)
{
    return first+(int32_t)(sample<<shift)/32768;
}

/* Whole5050 current/old ActorCommand C. Every real rand call updates its seed. */
__declspec(noinline) void WalkerKindSound(const WalkerContactContext *c,int32_t id)
{
    int32_t sound;
    switch(c->walkers[id].type){
    case Charioteer:case EnemyChariot:case EgyptianChariot:sound=13;break;
    case BazaarTrader:sound=RandomCue(CrtRandomNext(c->random),2,29);break;
    case Birds:sound=8;break;
    case Ostrich:sound=4;break;
    case Antelope:sound=5;break;
    case Transport:case Warship:case EnemyTransport:case EnemyWarship:case EgyptianWarship:case EgyptianTransport:sound=17;break;
    case Crocodile:sound=7;break;
    case Hyena:sound=0;break;
    case Hippo:sound=6;break;
    case Asp:sound=3;break;
    case Lion:sound=1;break;
    case Scorpion:sound=2;break;
    default:sound=RandomCue(CrtRandomNext(c->random),3,21);break;
    }
    WalkerSoundPlay(c->sound,id,sound,3);
}

__declspec(noinline) void FormationContactLoss(const WalkerContactContext *c,int32_t id)
{
    int16_t penalty;
    if(id==0)return;
    FormationCalculateFigures(c->formationCounts);
    const uint8_t members=c->formationCounts->formations[id].memberCount;
    /* Numerator1, denominator BYTE0..255: real percentage status is always VALUE. */
    const int32_t percentage=ScaleValueToPercent(1,members).value;
    if(percentage<8)penalty=-5;
    else if(percentage<10)penalty=-7;
    else if(percentage<14)penalty=-10;
    else if(percentage<20)penalty=-12;
    else if(percentage<30)penalty=-15;
    else penalty=-20;
    FormationChangeMoraleNative(c->formations,id,penalty);
}

void WalkerContactDamage(const WalkerContactContext *c,int32_t id,int32_t targetId)
{
    WalkerRecord *a=&c->walkers[id],*t=&c->walkers[targetId];
    const int32_t group=a->formationIndex,targetGroup=t->formationIndex;
    uint32_t power,defense,product,damage=0;
    int32_t counter;
    uint8_t kind,accumulated;
    if(id==targetId)return;
    if((uint32_t)t->owner==(uint32_t)*c->currentPlayer)return;
    kind=a->type;counter=a->marchTilesMoved;
    power=(uint32_t)c->properties[kind].attack;
    defense=(uint32_t)c->properties[kind].defense;
    if(counter>5&&counter<20)power*=4u;
    if(power!=0){
        product=(uint32_t)((int32_t)(30u-defense)/20)*power;
        if((int32_t)product>=0)damage=product;
    }
    accumulated=(uint8_t)((uint32_t)t->damage+(damage&255u));t->damage=accumulated;
    kind=t->type;
    if((int32_t)accumulated<=c->properties[kind].maximumDamage){
        WalkerCombatSound(c->sound,id);return;
    }
    if((uint8_t)WalkerTypeIsDangerousAnimal(kind)==0){
        if((uint8_t)WalkerTypeIsHerdAnimal(t->type)==0&&t->type!=Criminal){
            if((uint32_t)a->owner==(uint32_t)*c->currentPlayer){
                int32_t value=(int32_t)c->formations[group].strength+1;
                if(value>=100)value=100;
                c->formations[group].strength=(int16_t)value;
            }
        }
    }
    t->actionState=WalkerActionDying;t->waitTicks=0;
    WalkerKindSound(c,targetId);
    FormationContactLoss(c,targetGroup);
}

/* Both separately authenticated77-byte remaps share these seven exclusions. */
static int ContactKindSkipped(uint8_t kind)
{
    switch(kind){case FishingBoat:case Transport:case Warship:case EnemyTransport:case EnemyWarship:case EgyptianWarship:case EgyptianTransport:return 1;default:return 0;}
}

static void BeginPair(int32_t id,int32_t targetId,
    WalkerRecord *a,WalkerRecord *t)
{
    uint16_t targetX,targetY;
    uint8_t direction,state,queue;
    int32_t x,y,tx,ty;
    a->actionStateBeforeWait=a->actionState;a->actionState=WalkerActionFighting;
    a->opponentId=(int16_t)targetId;a->firstAttackerId=(int16_t)targetId;
    a->attackerCount=1;a->combatDelay=12;
    targetX=(uint16_t)t->x;
    if(targetX==(uint16_t)t->destinationX){
        targetY=(uint16_t)t->y;
        if(targetY==(uint16_t)t->destinationY){
            tx=(int16_t)targetX;ty=(int16_t)targetY;x=a->previousX;y=a->previousY;
        }else{tx=t->previousX;ty=t->previousY;x=a->previousX;y=a->previousY;}
    }else{tx=t->previousX;ty=t->previousY;x=a->previousX;y=a->previousY;}
    /* 0x004B1611: the fight's facing goes to the attack direction (+0x13),
       the walking direction (+0x11) stays as it was. */
    direction=(uint8_t)MapGeneralDirection(x,y,tx,ty);a->attackDirection=direction;
    if((int8_t)direction>=8)a->attackDirection=0;
    state=t->actionState;
    if(state!=WalkerActionFighting){
        t->actionStateBeforeWait=state;t->actionState=WalkerActionFighting;t->combatDelay=0;
        direction=(uint8_t)(a->attackDirection+4u);t->attackDirection=direction;
        if((int8_t)direction>=8)t->attackDirection=(uint8_t)(direction-8u);
    }
    queue=t->attackerCount;
    if(queue==0){t->firstAttackerId=(int16_t)id;t->opponentId=(int16_t)id;t->attackerCount=1;}
    else if(queue==1){t->secondAttackerId=(int16_t)id;t->attackerCount=2;}
}

void WalkerContactChain(const WalkerContactContext *c,int32_t id,int32_t candidate)
{
    WalkerRecord *a=&c->walkers[id],*t;
    const int32_t ownClass=c->properties[a->type].category;
    uint32_t steps=1;
    int eligible=0;
    if(ownClass<=WalkerCategoryNone||ownClass>=8)return;
    const uint8_t ownState=a->actionState;
    if(ownState==SoldierActionCharging){WalkerContactDamage(c,id,candidate);return;}
    t=&c->walkers[candidate];
    if(t->actionState==SoldierActionCharging||ownState==WalkerActionFighting)return;
    while(candidate>0){
        if(candidate==id)candidate=a->nextWalkerIdOnSameTile;
        else{
            t=&c->walkers[candidate];
            if(!ContactKindSkipped(t->type)){
                const int32_t targetClass=c->properties[t->type].category;
                if(t->state!=WalkerStateAlive||t->actionState==WalkerActionDying)eligible=0;
                else switch(ownClass){
                case WalkerCategoryArmed:if(targetClass==WalkerCategoryNative){if(t->actionState==IndigenousNativeActionGoingToAlert)eligible=1;}else if(targetClass==WalkerCategoryCriminal||targetClass==WalkerCategoryEnemy||targetClass==WalkerCategoryPredator)eligible=1;break;
                case WalkerCategoryEnemy:if(targetClass==WalkerCategoryCitizen||targetClass==WalkerCategoryArmed||targetClass==WalkerCategoryCriminal||targetClass==WalkerCategoryPredator)eligible=1;break;
                case WalkerCategoryCriminal:if(targetClass==WalkerCategoryArmed||targetClass==WalkerCategoryEnemy||targetClass==WalkerCategoryPredator)eligible=1;break;
                case WalkerCategoryCitizen:case WalkerCategoryPrey:if(targetClass==WalkerCategoryPredator)eligible=1;break;
                case WalkerCategoryPredator:if(targetClass==WalkerCategoryCitizen||targetClass==WalkerCategoryArmed||targetClass==WalkerCategoryEnemy||targetClass==WalkerCategoryCriminal||targetClass==WalkerCategoryPrey)eligible=1;break;
                default:break;
                }
                const uint8_t ownKind=a->type;
                if(ownKind==Criminal&&t->type==DeliveryMan&&t->resourceId==Gold){
                    a->actionState=CriminalActionUnseenTheft;a->waitTicks=0;t->state=WalkerStateDead;
                    CityRecord *p=&c->players[*c->currentPlayer];
                    p->walkerContactCounter+=1u;return;
                }
                if(ownKind==DeliveryMan&&a->resourceId==Gold&&t->type==Criminal){t->actionState=CriminalActionUnseenTheft;t->waitTicks=0;a->state=WalkerStateDead;return;}
                if(ownKind==Herbalist&&t->type==PlaguedCitizen){t->state=WalkerStateDead;return;}
                if(ownKind==PlaguedCitizen&&t->type==Herbalist){a->state=WalkerStateDead;return;}
                CityRecord *p=&c->players[*c->currentPlayer];
                if(p->templeComplexPlaced!=0){
                    if(BuildingGroupIndex(c->buildings,p->templeComplexBuildingId)==Bast){
                        p=&c->players[*c->currentPlayer];
                        if(TempleUpgradePresent(c->buildings,p->templeComplexBuildingId,1)){
                            if(a->type==Priest&&BuildingGroupIndex(c->buildings,a->buildingId)==Bast){if(t->type==PlaguedCitizen){t->state=WalkerStateDead;return;}}
                            if(a->type==PlaguedCitizen&&t->type==Priest){if(BuildingGroupIndex(c->buildings,t->buildingId)==Bast){a->state=WalkerStateDead;return;}}
                        }
                    }
                }
                if(eligible){
                    if(t->actionState!=WalkerActionFighting||t->attackerCount<2){BeginPair(id,candidate,a,t);return;}
                    eligible=0;
                }
            }
            candidate=t->nextWalkerIdOnSameTile;
        }
        ++steps;if(steps>=1000)return;
    }
}

void WalkerScanNeighborContacts(const WalkerContactContext *c,int32_t id)
{
    WalkerRecord *a=&c->walkers[id];
    const uint32_t tile=(uint32_t)a->gridOffset;
    for(uint32_t i=0;i<8;++i){
        if(a->actionState==WalkerActionFighting)break;
        const int32_t delta=c->adjacentGridOffsets[i];
        if(ContactKindSkipped(a->type))continue;
        WalkerContactChain(c,id,c->gridHeads[tile+(uint32_t)delta]);
    }
}
