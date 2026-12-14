#include "runtime/NativeLeafQueries.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingTypeIds.h"
#include <stddef.h>
#include "building/BuildingStateIds.h"
#include "rendering/OverlayIds.h"

_Static_assert(sizeof(void *)==4&&offsetof(IndexedChainNode,key)==8,"native indexed node");
_Static_assert(sizeof(PopulationLeafPlayer)==0x49d8,"native census stride");
_Static_assert(offsetof(PopulationLeafPlayer,peopleAtAge)==4,"census WORD origin");
_Static_assert(sizeof(ScenarioEvent)==124&&offsetof(ScenarioEvent,type)==2,"event BYTE");
_Static_assert(offsetof(NativeLegionRecord,deploymentStatus)==0x82,"formation status WORD");
_Static_assert(offsetof(WalkerQueryRecord,requestEventId)==0x132,"ship status WORD");

/* Original decompiled void body lost the observed EAX result. Native8
 * instructions and sole consumer prove this pointer-returning algorithm. */
IndexedChainNode *IndexedChainFind(IndexedChainNode *node,int32_t minimum)
{
    while(((volatile IndexedChainNode *)node)->key<minimum)
        node=((volatile IndexedChainNode *)node)->next;
    return node;
}

/* Native consumer reads AL only; upper EAX contains incidental scaled ids. */
uint8_t WalkerGroupStatusNonnegative(const WalkerQueryRecord *walkers,
    const NativeLegionRecord *formations,int32_t id)
{
    const WalkerQueryRecord *w=&walkers[id];
    switch(w->type){
    case Archer:case Infantry:case Charioteer:return (uint8_t)(formations[w->formationId60].deploymentStatus>=0);
    case Transport:case Warship:return (uint8_t)(w->requestEventId>=0);
    default:return 0;
    }
}

uint32_t TradeShipAssignmentInvalid(const WalkerQueryRecord *walkers,
    const BuildingTypeRecord *buildings,int32_t id)
{
    const BuildingTypeRecord *b=&buildings[walkers[id].entertainmentBuildingId];
    if(b->state!=BuildingStateInUse)return 1;
    if(b->buildingType!=Dock&&b->buildingType!=DockUp)return 1;
    if(b->numWorkers<=0)return 1;
    return b->runtimeValueB4!=id;
}

uint8_t BuildingOverlayAllows(const BuildingTypeRecord *buildings,
    const volatile uint32_t *currentMode,const int32_t *const *typeLists,int32_t id)
{
    const uint32_t mode=*currentMode;
    if(mode==OverlayHideCliffs)return 1;
    if(mode==8&&buildings[id].ruinTimer!=0)return 1;
    const int32_t *types=typeLists[mode];
    if(types==NULL)return 0;
    return (uint8_t)BuildingTypeInList(buildings,id,types);
}

/* Native ECX is the count/table object; physical AL is the sole result used.
 * The old frame adapter exposed incoming EAX solely to preserve unused bits. */
uint8_t EventDeferredAllows(const DeferredEventFilter *c,int32_t index)
{
    const int32_t first=*c->minimumIndex;
    if(first<0||first>index)return 0;
    if(index<0||index>=*c->eventCount)return 0;
    const volatile ScenarioEvent *event=&c->events[index];
    if(event==NULL)return 0;
    const uint8_t type=event->type,phase=*c->phase;
    return (uint8_t)(type==2?phase!=0:phase==0);
}

/* Whole current/old Unit02042 algorithm. A negative count retains native
 * nonzero/modulo32 behavior; original ten-consecutive-empty exit is kept. */
void PopulationRemoveFromDecade(volatile PopulationLeafPlayer *players,
    int32_t player,int32_t decade,int32_t count)
{
    uint32_t remaining=(uint32_t)count,cursor=0,misses=0;
    const uint32_t start=(uint32_t)decade*10u;
    while(remaining!=0&&misses<10){
        volatile int16_t *age=&players[player].peopleAtAge[start+cursor];
        const int16_t value=*age;
        if(value>0){*age=(int16_t)(value-1);--remaining;misses=0;}
        else ++misses;
        if(++cursor>=10)cursor=0;
    }
}

/* Full graph-date RAM algorithm from Unit02053. The sole native caller
 * overwrites EAX before use; no incidental arithmetic result is invented. */
void PopulationGraphDates(const PopulationGraphContext *c,int32_t distance)
{
    const uint32_t player=*c->currentPlayer;
    const int32_t years=distance/12,remainder=distance%12;
    uint32_t year,month;
    if(c->players[player].recordedMonths<=distance){
        year=(uint32_t)(int32_t)*c->scenarioStartYear;
        c->dates->startMonth=0;c->dates->startYear=(int32_t)year;
        c->dates->endMonth=remainder;
        c->dates->endYear=(int32_t)(year+(uint32_t)years);
        return;
    }
    year=(uint32_t)*c->currentYear;c->dates->endYear=(int32_t)year;
    month=(uint32_t)*c->currentMonth-1u;c->dates->endMonth=(int32_t)month;
    if((int32_t)month<0){month+=12u;--year;c->dates->endMonth=(int32_t)month;c->dates->endYear=(int32_t)year;}
    month-=(uint32_t)remainder;c->dates->startMonth=(int32_t)month;
    if((int32_t)month<0){month+=12u;c->dates->startMonth=(int32_t)month;}
    /* Native deliberately does not borrow another year for this correction. */
    c->dates->startYear=(int32_t)(year-(uint32_t)years);
}

void PyramidEntryRoadCoordinates(const SpecialEntryMap *map,
    int32_t id,volatile int32_t *x,volatile int32_t *y)
{
    const volatile BuildingTypeRecord *buildings=map->buildings;
    const uint32_t root=(uint32_t)id-(uint32_t)(int32_t)buildings[id].subtype;
    const int32_t style=*map->pyramidStyle;
    const uint8_t variant=buildings[root].pyramidSizeVariant;
    uint32_t selected;
    if(style==5)selected=root+(uint32_t)map->mastabaEntries[variant].entry;
    else selected=root+(uint32_t)map->pyramidEntries[variant].entry;
    *x=buildings[selected].roadAccessX;
    *y=buildings[selected].roadAccessY;
}
