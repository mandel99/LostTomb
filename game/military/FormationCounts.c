#include "military/FormationCounts.h"
#include "walker/WalkerMotionIds.h"
#include "military/TransportBoats.h"
#include "building/TypeQueries.h"
#include "core/MemoryFill.h"
#include "core/StaticObjects.h"
#include "walker/WalkerTypeIds.h"

#include <stddef.h>
#include <string.h>
#include "walker/WalkerStateIds.h"
#include "military/FormationIds.h"

_Static_assert(sizeof(FormationCountRecord)==144 &&
    offsetof(FormationCountRecord,fields.members)==8 &&
    offsetof(FormationCountRecord,fields.memberCount)==40 &&
    offsetof(FormationCountRecord,fields.flag42)==66 &&
    offsetof(FormationCountRecord,fields.damageTotal)==74 &&
    offsetof(FormationCountRecord,fields.modelTotal)==76 &&
    offsetof(FormationCountRecord,fields.ready)==90 &&
    offsetof(FormationCountRecord,fields.flag67)==103 &&
    offsetof(FormationCountRecord,fields.skip69)==105 &&
    offsetof(FormationCountRecord,fields.eventId)==120,
    "native formation fields");
_Static_assert(WalkerRecordCount==2000 &&
    sizeof(WalkerQueryRecord)==388 &&
    offsetof(WalkerQueryRecord,type)==10 &&
    offsetof(WalkerQueryRecord,state)==14 &&
    offsetof(WalkerQueryRecord,direction)==17 &&
    offsetof(WalkerQueryRecord,damage)==29 &&
    offsetof(WalkerQueryRecord,actionState)==56 &&
    offsetof(WalkerQueryRecord,formationId60)==96 &&
    sizeof(FormationUnitModel)==56 && sizeof(ScenarioEvent)==124,
    "native recount input strides");

static int Eligible(const WalkerQueryRecord *walker)
{
    uint32_t kind=walker->type;
    if((kind>=Archer && kind<=Charioteer)||(kind>=EnemyArcher && kind<=Enemy53)||kind==KingdomSoldier) return 1;
    if((uint8_t)WalkerTypeIsHerdAnimal((int32_t)kind)!=0) return 1;
    if((uint8_t)WalkerTypeIsDangerousAnimal(walker->type)!=0)
        return 1;
    kind=walker->type;
    return kind==BedouinInfantry || kind==EgyptianInfantry || kind==EgyptianArcher || kind==EgyptianChariot;
}

void FormationCalculateFigures(const FormationCountContext *c)
{
    for(int32_t id=1;id<50;++id){
        FormationCountRecord *const formation=&c->formations[id];
        for(int32_t i=0;i<8;++i) formation->words[2+i]=0;
        formation->fields.memberCount=0;
        formation->fields.allMembersFlag=1;
        formation->fields.damageTotal=0;
        formation->fields.modelTotal=0;
    }
    for(int32_t id=1;id<WalkerRecordCount;++id){
        WalkerQueryRecord *const walker=&c->walkers[id];
        if(walker->state!=WalkerStateAlive || walker->actionState==WalkerActionDying || !Eligible(walker))
            continue;
        FormationCountRecord *const formation=
            &c->formations[walker->formationId60];
        ++formation->fields.memberCount;
        formation->fields.modelTotal=(uint16_t)(formation->fields.modelTotal+
            c->models[walker->type].value);
        formation->fields.damageTotal=(uint16_t)(
            formation->fields.damageTotal+walker->damage);
        if(((const uint8_t *)walker)[0x63]!=1)
            formation->fields.allMembersFlag=0;
        for(int32_t slot=0;slot<16;++slot) if(formation->fields.members[slot]==0){
            ((uint8_t *)walker)[0x62]=(uint8_t)slot;
            formation->fields.members[slot]=(int16_t)id;
            break;
        }
    }
    *c->totals[3]=0;*c->totals[2]=0;*c->totals[1]=0;*c->totals[0]=0;
    int32_t removedCount=0;
    for(int32_t id=1;id<50;++id){
        FormationCountRecord *const formation=&c->formations[id];
        if(formation->fields.state!=FormationStateInUse || formation->fields.skip69!=0) continue;
        if(formation->fields.flag42==0){
            if(formation->fields.memberCount!=0){
                ++*c->totals[3];
                *c->totals[2]+=formation->fields.memberCount;
            }else{
                const int32_t event=formation->fields.eventId;
                int32_t i=0;
                while(i<removedCount && c->eventIds[i]!=event) ++i;
                if(i==removedCount){
                    c->eventIds[removedCount]=event;
                    c->eventFlags[removedCount]=1;
                    ++removedCount;
                }
                MemoryFillBytes(formation->words,144,0);
            }
        }else if(formation->fields.memberCount!=0){
            const uint16_t previousReady=formation->fields.ready;
            formation->fields.ready=1;
            for(int32_t i=0;i<formation->fields.memberCount;++i){
                /* Native count is not clamped to the16 roster slots. */
                int16_t walker;
                memcpy(&walker,(const uint8_t *)c->formations+
                    (size_t)id*144+8+(size_t)i*2,sizeof(walker));
                if(walker!=0 && c->walkers[walker].direction!=WalkerDirectionArrived)
                    formation->fields.ready=0;
            }
            ++*c->totals[1];
            *c->totals[0]+=formation->fields.memberCount;
            if(formation->fields.type==Charioteer){
                if(previousReady==0 && formation->fields.ready==1)
                    (void)NativeReturnZero0047d350();
                *c->totals[0]+=formation->fields.memberCount>>1;
            }
        }
    }
    static const uint8_t resetOrder[7]={8,10,7,5,6,0,1};
    for(int32_t i=0;i<7;++i) c->playerCounters[resetOrder[i]]=0;
    for(int32_t id=1;id<50;++id){
        FormationCountRecord *const formation=&c->formations[id];
        if(formation->fields.state!=FormationStateInUse) continue;
        if(formation->fields.flag42==0){
            const int32_t event=formation->fields.eventId;
            for(int32_t i=0;i<removedCount;++i)
                if(c->eventIds[i]==event) c->eventFlags[i]=0;
        }else{
            const int onShip=FormationLegionIsOnShip(
                formation->fields.members,c->walkers)!=0;
            ++c->playerCounters[7];
            ++c->playerCounters[onShip?5:6];
            if(formation->fields.flag67!=0 && formation->fields.memberCount!=0){
                ++c->playerCounters[8];
                ++c->playerCounters[onShip?0:1];
            }
            c->playerCounters[10]=(uint8_t)(c->playerCounters[10]+
                formation->fields.memberCount);
        }
    }
    for(int32_t i=0;i<removedCount;++i){
        if(c->eventFlags[i]==0) continue;
        const int32_t event=c->eventIds[i];
        if(event>=0 && event<*c->eventCount)
            ((uint8_t *)&c->events[event])[50]=0;
    }
}
