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
#include "military/FormationRecord.h"

_Static_assert(WalkerRecordCount==2000 &&
    sizeof(WalkerRecord)==388 &&
    offsetof(WalkerRecord,type)==10 &&
    offsetof(WalkerRecord,state)==14 &&
    offsetof(WalkerRecord,direction)==17 &&
    offsetof(WalkerRecord,damage)==29 &&
    offsetof(WalkerRecord,actionState)==56 &&
    offsetof(WalkerRecord,formationIndex)==96 &&
    sizeof(FormationUnitModel)==56 && sizeof(ScenarioEvent)==124,
    "native recount input strides");

static int Eligible(const WalkerRecord *walker)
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
        FormationRecord *const formation=&c->formations[id];
        for(int32_t i=0;i<LegionWalkerCount;++i) formation->memberIds[i]=0;
        formation->memberCount=0;
        formation->isAtFort=1;
        formation->damageTotal=0;
        formation->hitPointsTotal=0;
    }
    for(int32_t id=1;id<WalkerRecordCount;++id){
        WalkerRecord *const walker=&c->walkers[id];
        if(walker->state!=WalkerStateAlive || walker->actionState==WalkerActionDying || !Eligible(walker))
            continue;
        FormationRecord *const formation=
            &c->formations[walker->formationIndex];
        ++formation->memberCount;
        formation->hitPointsTotal=(uint16_t)(formation->hitPointsTotal+
            c->models[walker->type].value);
        formation->damageTotal=(uint16_t)(
            formation->damageTotal+walker->damage);
        if(((const uint8_t *)walker)[0x63]!=1)
            formation->isAtFort=0;
        for(int32_t slot=0;slot<16;++slot) if(formation->memberIds[slot]==0){
            ((uint8_t *)walker)[0x62]=(uint8_t)slot;
            formation->memberIds[slot]=(int16_t)id;
            break;
        }
    }
    *c->totals[3]=0;*c->totals[2]=0;*c->totals[1]=0;*c->totals[0]=0;
    int32_t removedCount=0;
    for(int32_t id=1;id<50;++id){
        FormationRecord *const formation=&c->formations[id];
        if(formation->state!=FormationStateInUse || formation->herdKind!=0) continue;
        if(formation->isLegion==0){
            if(formation->memberCount!=0){
                ++*c->totals[3];
                *c->totals[2]+=formation->memberCount;
            }else{
                const int32_t event=formation->invasionEventId;
                int32_t i=0;
                while(i<removedCount && c->eventIds[i]!=event) ++i;
                if(i==removedCount){
                    c->eventIds[removedCount]=event;
                    c->eventFlags[removedCount]=1;
                    ++removedCount;
                }
                MemoryFillBytes((uint32_t *)(void *)formation,sizeof(*formation),0);
            }
        }else if(formation->memberCount!=0){
            const uint16_t previousReady=formation->allMembersInPlace;
            formation->allMembersInPlace=1;
            for(int32_t i=0;i<formation->memberCount;++i){
                /* Native count is not clamped to the16 roster slots. */
                int16_t walker;
                memcpy(&walker,(const uint8_t *)formation->memberIds+
                    (size_t)i*sizeof(walker),sizeof(walker));
                if(walker!=0 && c->walkers[walker].direction!=WalkerDirectionArrived)
                    formation->allMembersInPlace=0;
            }
            ++*c->totals[1];
            *c->totals[0]+=formation->memberCount;
            if(formation->walkerType==Charioteer){
                if(previousReady==0 && formation->allMembersInPlace==1)
                    (void)NativeReturnZero();
                *c->totals[0]+=formation->memberCount>>1;
            }
        }
    }
    static const uint8_t resetOrder[7]={8,10,7,5,6,0,1};
    for(int32_t i=0;i<7;++i) c->playerCounters[resetOrder[i]]=0;
    for(int32_t id=1;id<50;++id){
        FormationRecord *const formation=&c->formations[id];
        if(formation->state!=FormationStateInUse) continue;
        if(formation->isLegion==0){
            const int32_t event=formation->invasionEventId;
            for(int32_t i=0;i<removedCount;++i)
                if(c->eventIds[i]==event) c->eventFlags[i]=0;
        }else{
            const int onShip=FormationLegionIsOnShip(
                formation->memberIds,c->walkers)!=0;
            ++c->playerCounters[7];
            ++c->playerCounters[onShip?5:6];
            if(formation->empireService!=0 && formation->memberCount!=0){
                ++c->playerCounters[8];
                ++c->playerCounters[onShip?0:1];
            }
            c->playerCounters[10]=(uint8_t)(c->playerCounters[10]+
                formation->memberCount);
        }
    }
    for(int32_t i=0;i<removedCount;++i){
        if(c->eventFlags[i]==0) continue;
        const int32_t event=c->eventIds[i];
        if(event>=0 && event<*c->eventCount)
            ((uint8_t *)&c->events[event])[50]=0;
    }
}
