#include "ui/WalkerPhraseLive.h"
#include "walker/WalkerActionIds.h"
#include "commerce/ResourceIds.h"
#include "walker/WalkerTypeIds.h"
#include "ui/CityUndoLive.h"
#include "core/StaticObjects.h"
#include "building/BuildingTypeIds.h"
#include <stddef.h>
#include <limits.h>
#include "building/BuildingStateIds.h"
#include "commerce/TradeIds.h"

_Static_assert(sizeof(WalkerPhrasePlayer)==0x49d8,"native player stride");
_Static_assert(offsetof(WalkerPhrasePlayer,tradeState)==0x281a &&
    offsetof(WalkerPhrasePlayer,resourcePermissions)==0x28aa &&
    offsetof(WalkerPhrasePlayer,labor)==0x2b20 &&
    offsetof(WalkerPhrasePlayer,godDisplayedMoods)==0x438e &&
    offsetof(WalkerPhrasePlayer,resourceStock)==0x48e4 &&
    offsetof(WalkerPhrasePlayer,raTradeBonusMonths)==0x4978 &&
    offsetof(WalkerPhrasePlayer,boatsOut)==0x4994,
    "native player phrase/trade offsets");
_Static_assert(sizeof(WalkerPhraseTrader)==106 &&
    offsetof(WalkerPhraseTrader,route)==4 &&
    offsetof(WalkerPhraseTrader,imports)==42,"native external trader view");
_Static_assert(sizeof(WalkerPhraseResource)==88,"native resource stride");
_Static_assert(sizeof(WalkerQueryRecord)==388 &&
    offsetof(WalkerQueryRecord,reserved07c)==0x7c &&
    offsetof(WalkerQueryRecord,reserved131)==0x131 &&
    offsetof(WalkerQueryRecord,reserved066)==0x66 &&
    offsetof(WalkerQueryRecord,reserved06e)==0x6e,
    "native walker phrase overlays");
_Static_assert(sizeof(ScenarioEvent)==124 && sizeof(LaborCategory)==20,
    "native event and labor strides");

#define Counter(w) ((w)->reserved07c[0])
#define Message(w) ((w)->reserved07c[1])
#define Group(w) ((w)->reserved131)
#define Amount(w) ((w)->reserved066[0])

static volatile WalkerPhrasePlayer *Player(const WalkerPhraseContext *c)
{return &c->players[*c->currentPlayer];}
static ScenarioEvent *NextInvasion(const WalkerPhraseContext *c,
    const ScenarioEvent *previous)
{
    return ScenarioInvasionNext(c->events,*c->eventCount,previous,false,
        c->invasionSearchFlag,c->currentEventIndex);
}
static uint32_t InvasionRunning(const WalkerPhraseContext *c)
{
    ScenarioEvent *event=NextInvasion(c,NULL);
    while(event!=NULL){
        if(EventIsRunning(event,c->calendar)!=0)return 1;
        event=NextInvasion(c,event);
    }
    return 0;
}

/* These are native inline signed-IDIV sites, unlike4CDE60's zero-denominator
 * return. Preserve wrapped numerator and report both actual#DE conditions. */
static WalkerPhraseStatus SignedPercent(uint32_t amount,uint32_t total,
    int32_t *result)
{
    const int32_t numerator=(int32_t)(amount*100u),denominator=(int32_t)total;
    if(denominator==0)return WalkerPhraseDivideByZero;
    if(numerator==INT32_MIN && denominator==-1)return WalkerPhraseDivideOverflow;
    *result=numerator/denominator;return WalkerPhraseValue;
}

/* Complete existing MessageCategory C,263 native instructions. Category2's
 * sticky preceding weight and the final mutually suppressing3/6 slots remain. */
WalkerPhraseResult WalkerPhraseBuildWeights(
    const WalkerPhraseContext *c,volatile uint8_t weights[8],
    volatile uint8_t *allDefaults)
{
    WalkerPhraseResult result={WalkerPhraseValue,0};
    *(volatile uint32_t *)(volatile void *)weights=0;
    *(volatile uint32_t *)(volatile void *)(weights+4)=0;
    uint32_t blocked=0,weight=0,sum=0;
    ScenarioEvent *event=NextInvasion(c,NULL);
    while(event!=NULL){
        if((event->flags&0x10u)!=0){blocked=(event->flags>>2)&1u;break;}
        event=NextInvasion(c,event);
    }
    const uint32_t current=InvasionRunning(c);
    for(uint32_t index=0;index<8;++index){
        uint32_t clear=0;int32_t value;
        switch(index){
        case 0:
            value=Player(c)->healthRating;
            weight=value<20?8u:value<30?6u:value<40?4u:1u;clear=weight!=1;break;
        case 1:
            value=Player(c)->foodMonths;
            weight=value<1?6u:value<2?4u:1u;clear=weight!=1;break;
        case 2:
            if(current==0)weight=1;
            else if(*c->legionCount==0 && Player(c)->militaryCount==0){weight=8;clear=1;}
            break;
        case 3:{
            volatile WalkerPhrasePlayer *const p=Player(c);
            uint32_t allocated=0,demand=0;
            for(uint32_t i=0;i<10;++i)allocated+=(uint32_t)p->labor[i].allocated;
            for(uint32_t i=0;i<10;++i)demand+=(uint32_t)p->labor[i].demand;
            if(demand==0)weight=1;
            else{
                result.status=SignedPercent(allocated,demand,&value);
                if(result.status!=WalkerPhraseValue)return result;
                value=(int32_t)(100u-(uint32_t)value);
                weight=value>20?8u:value>10?6u:value>5?4u:1u;
            }
            clear=weight!=1;break;
        }
        case 4:{
            volatile WalkerPhrasePlayer *const p=Player(c);
            int32_t minimum=100;
            for(uint32_t i=0;i<5;++i){value=p->godDisplayedMoods[i];if(value<minimum)minimum=value;}
            weight=minimum<=20?6u:minimum<=30?4u:1u;clear=weight!=1;break;
        }
        case 5:
            if(blocked!=0)weight=0;
            else{value=Player(c)->kingdomRating;weight=value<=0?8u:value<20?6u:value<40?4u:1u;clear=weight!=1;}
            break;
        case 6:{
            volatile WalkerPhrasePlayer *const p=Player(c);
            const uint32_t total=p->population;
            if(total==0)weight=1;
            else{
                result.status=SignedPercent(p->freeWorkers,total,&value);
                if(result.status!=WalkerPhraseValue)return result;
                weight=value>17?8u:value>10?6u:value>5?4u:1u;
            }
            clear=weight!=1;break;
        }
        case 7:
            value=Player(c)->averageEntertainment;weight=value<=0?6u:value<20?4u:1u;clear=weight!=1;break;
        }
        if(clear!=0)*allDefaults=0;
        sum+=weight;weights[index]=(uint8_t)weight;
    }
    const uint8_t third=weights[3];
    if(third==1 && weights[6]>=1){weights[3]=0;result.value=sum-1u;return result;}
    if(third>1 && weights[6]==1){weights[6]=0;--sum;}
    result.value=sum;return result;
}

/* Complete63-instruction53C060. Native selector is bitwise AND, not modulo.
 * The producer's fullDWORD total goes to IDIV; no incoming EAX is needed. */
WalkerPhraseResult WalkerPhraseChooseCategory(const WalkerPhraseContext *c)
{
    uint8_t allDefaults=1;
    WalkerPhraseResult result=WalkerPhraseBuildWeights(c,c->weights,&allDefaults);
    if(result.status!=WalkerPhraseValue)return result;
    const uint32_t total=result.value;
    uint32_t percentSum=0,cumulative=0,index;int32_t percentage;
    for(index=0;index<8;++index){
        result.status=SignedPercent(c->weights[index],total,&percentage);
        if(result.status!=WalkerPhraseValue)return result;
        percentSum+=(uint32_t)percentage;
    }
    const uint32_t selector=*c->randomSecond7&percentSum;
    if(allDefaults!=0){result.value=9;return result;}
    for(index=0;index<8;++index){
        result.status=SignedPercent(c->weights[index],total,&percentage);
        if(result.status!=WalkerPhraseValue)return result;
        cumulative+=(uint32_t)percentage;
        if((int32_t)selector<=(int32_t)cumulative)break;
    }
    if(index==8)index=7;
    result.value=c->weights[index]==1?8u:index;return result;
}

/* Actual-layout adaptation of the existing42-instruction processing scan.
 * The existing4894A0 wrapper only supplies building X/Y to489470, so borrow
 * those actual264-byte fields directly instead of constructing another pool. */
uint8_t WalkerPhraseProcessingBlocked(const WalkerPhraseContext *c)
{
    const uint32_t mode=*c->processingMode;
    if(mode==1 || mode==2 || mode==3)return 0;
    for(int32_t id=1;id<4000;++id){
        const BuildingTypeRecord *const b=&c->buildings[id];
        if(b->state!=BuildingStateInUse)continue;
        if((uint8_t)BuildingIsFarm(c->buildings,id)==0)continue;
        if((uint8_t)RegionHasActiveOccupant(c->occupancy,b->x,b->y,3,3)==0)continue;
        if(b->runtimeValueB4!=0)continue;
        const volatile WalkerPhrasePlayer *const p=Player(c);
        if(BuildingResourceIsPermitted(c->buildings,id,
            (const int16_t *)(const void *)p->resourcePermissions)==0)return 1;
    }
    return 0;
}

static int32_t AdjustedQuota(const WalkerPhraseContext *c,int32_t value)
{
    const volatile WalkerPhrasePlayer *const p=Player(c);
    const int16_t first=p->raTradeBonusMonths,second=p->raTradePenaltyMonths,third=p->raTradeMinorPenaltyMonths;
    return GodsRaAdjustValue(value,first,second,third);
}
static uint16_t TradeState(const volatile WalkerPhrasePlayer *p,int32_t resource)
{
    /* Original reads this WORD before its resource-domain guard. */
    const uintptr_t at=(uintptr_t)p+offsetof(WalkerPhrasePlayer,tradeState)+
        (uint32_t)resource*2u;
    return *(const volatile uint16_t *)at;
}

/* Whole107/114-instruction existing StorageTrade C; all quota adjustment is
 * the real canonical4C5240 with actual three selected-player WORD inputs. */
uint32_t WalkerPhraseTradeCanExport(const WalkerPhraseContext *c,
    uint32_t owner,int32_t trader,int32_t resource)
{
    const volatile WalkerPhrasePlayer *const p=&c->players[owner];
    if(TradeState(p,resource)!=2 && TradeState(p,resource)!=TradeStatusExportSurplus)return 0;
    if(resource==Unused27 || resource<0 || resource>=36)return 0;
    const uint32_t table=(uint32_t)resource+(uint32_t)c->traders[trader].route*36u;
    const int32_t quota=AdjustedQuota(c,c->routeLimits[table]);
    if(trader!=0){
        const uint32_t fresh=(uint32_t)resource+(uint32_t)c->traders[trader].route*36u;
        if(c->routeTraded[fresh]>=quota)return 0;
    }
    const int32_t stock=p->resourceStock[resource];
    if(TradeState(p,resource)==TradeStatusExport){if(stock<=(int32_t)p->tradeKeep[resource]*100)return 0;}
    else if(stock<=c->exportKeep[resource])return 0;
    if(trader!=0 && c->traders[trader].exports[resource]==0)return 0;
    return 1;
}
uint32_t WalkerPhraseTradeCanImport(const WalkerPhraseContext *c,
    uint32_t owner,int32_t trader,int32_t resource)
{
    if(Player(c)->treasury<=-5000)return 0;
    const volatile WalkerPhrasePlayer *const p=&c->players[owner];
    if(TradeState(p,resource)!=1 && TradeState(p,resource)!=TradeStatusImportAsNeeded)return 0;
    if(resource==Unused27 || resource<0 || resource>=36)return 0;
    if(c->traders[trader].imports[resource]==0)return 0;
    const uint32_t table=(uint32_t)resource+(uint32_t)c->traders[trader].route*36u;
    const int32_t quota=AdjustedQuota(c,c->routeLimits[table]);
    const uint32_t fresh=(uint32_t)resource+(uint32_t)c->traders[trader].route*36u;
    if(c->routeTraded[fresh]>=quota)return 0;
    const int32_t stock=p->resourceStock[resource];
    if(resource<Grain)return 0;
    if(TradeState(p,resource)==TradeStatusImport)return stock<(int32_t)p->tradeKeep[resource]*100;
    return stock<c->exportKeep[resource];
}

/* Whole66-instruction45CF50, including the original eight links and slot0. */
uint32_t WalkerPhraseStorageCanExport(const WalkerPhraseContext *c,
    int32_t walker,uint32_t owner,int32_t building,int32_t trader)
{
    int32_t node=building;
    const int32_t kind=c->buildings[node].buildingType;
    if((kind!=StorageYard && kind!=StorageYardUp) || c->walkers[walker].reserved06e[1]>=8)return 0;
    for(uint32_t i=0;i<8;++i){
        node=c->buildings[node].nextStorageBuildingId;if(node<=0)continue;
        if(c->buildings[node].loadsStoredRender<=0)continue;
        const int32_t resource=c->buildings[node].subtype;
        if(WalkerPhraseTradeCanExport(c,owner,trader,resource)!=0 &&
            StorageyardResourceAmount(c->buildings,building,c->buildings[node].subtype)>=100)return 1;
    }
    return 0;
}

/* Whole160-instruction45D180. The parameter player's cursor and the live
 * selected player's policy index intentionally remain distinct. */
uint32_t WalkerPhraseStorageCanImport(const WalkerPhraseContext *c,
    int32_t walker,uint32_t owner,int32_t building,int32_t trader)
{
    int32_t node=building;
    const int32_t kind=c->buildings[node].buildingType;
    if(kind!=StorageYard && kind!=StorageYardUp)return 0;
    /* WORD numerator*100 cannot overflow IDIV for any DWORD denominator;
     * denominator0 is the real4CDE60 zero-return case. Result is discarded. */
    (void)ScaleValueToPercent(c->buildings[node].numWorkers,c->models[kind].laborers);
    if((int16_t)c->walkers[walker].destinationPayload074>=8)return 0;
    const uint32_t slot=c->buildings[node].storageId;
    int32_t eligible=0;
    for(int32_t resource=Grain;resource<36;++resource){
        const uint8_t policy=c->storages[slot].resourceState[resource];
        if(policy!=1 && policy!=3 &&
            CityUndoStorageLimitExceeded(c->buildings,c->storages,building,0,resource)==0 &&
            CityUndoStorageLimitExceeded(c->buildings,c->storages,building,100,resource)==0 &&
            WalkerPhraseTradeCanImport(c,owner,trader,resource)!=0)++eligible;
    }
    if(eligible<=0)return 0;
    volatile uint32_t *const cursor=&c->players[owner].caravanImportResource;
    const uint32_t allowed=WalkerPhraseTradeCanImport(c,owner,trader,(int32_t)*cursor);
    uint8_t policy=c->storages[slot].resourceState[Player(c)->caravanImportResource];
    if(policy==1 || allowed==0){
        uint32_t i;
        for(i=1;i<36;++i){
            *cursor=*cursor+1u;if((int32_t)*cursor>=36)*cursor=1;
            policy=c->storages[slot].resourceState[Player(c)->caravanImportResource];
            if(policy!=1 && WalkerPhraseTradeCanImport(c,owner,trader,(int32_t)*cursor)!=0)break;
        }
        if(i==36)return 0;
    }
    for(uint32_t i=0;i<8;++i){
        node=c->buildings[node].nextStorageBuildingId;if(node<=0)continue;
        const int16_t amount=c->buildings[node].loadsStoredRender;
        if(amount<400 && (amount==0 || WalkerPhraseTradeCanImport(c,owner,trader,c->buildings[node].subtype)!=0))return 1;
    }
    return 0;
}

static void CycleCounter(volatile WalkerQueryRecord *w,uint32_t limit,uint8_t reset)
{
    const uint8_t next=(uint8_t)(Counter(w)+1u);Counter(w)=next;
    if(next>=limit)Counter(w)=reset;
}
static uint32_t TargetDistance(const WalkerPhraseContext *c,
    const volatile WalkerQueryRecord *w)
{
    const int32_t targetX=w->sourceX,x=w->destinationX;
    const int32_t targetY=w->sourceY,y=w->destinationY;
    const uint32_t dx=(uint32_t)(x>targetX?x-targetX:targetX-x);
    const uint32_t dy=(uint32_t)(y>targetY?y-targetY:targetY-y);
    *c->distanceX=dx;*c->distanceY=dy;
    return dx>=dy?dx:dy;
}
static WalkerPhraseStatus Commit(const WalkerPhraseContext *c,
    volatile WalkerQueryRecord *w,uint32_t value)
{
    Message(w)=(uint8_t)value;*c->sharedResult=value;return WalkerPhraseValue;
}
static WalkerPhraseStatus Finish(const WalkerPhraseContext *c,
    volatile WalkerQueryRecord *w,uint32_t value)
{
    static const uint8_t groups[8]={8,13,2,1,11,5,1,10};
    if(value==UINT32_MAX){
        switch(w->type){
        case Citizen:case TaxCollectorWalker:case Fireman:case Juggler:case Musician:case Dancer:case SenetPlayer:case Priest:
        case Teacher:case Librarian:case DentistWalker:case PhysicianWalker:case Embalmer:case Worker:case BazaarBuyer:case Scribe:
        case WaterCarrier:case Constable:case Magistrate:case Zookeeper:{
            const WalkerPhraseResult selected=WalkerPhraseChooseCategory(c);
            if(selected.status!=WalkerPhraseValue)return selected.status;
            value=selected.value;*c->sharedResult=value;
            Group(w)=value==9 || value==8?13:groups[value];break;
        }
        default:break;
        }
    }
    Message(w)=(uint8_t)value;return WalkerPhraseValue;
}
static WalkerPhraseStatus EmploymentPercent(
    const volatile WalkerPhrasePlayer *p,int32_t *value)
{
    const uint32_t a=p->taxCollectedPeople,b=p->taxCollectedHouses;
    const uint32_t c=p->taxUncollectedPeople,d=p->taxUncollectedHouses;
    return SignedPercent(a+b,c+d+a+b,value);
}

/* Complete976-instruction ActorMessage C. Ordinary C case groups preserve
 * native cached values, BYTE publications and fresh owner/building/trader
 * reads. The4F7E50 caller consumes effects only; no incoming-EAX API exists. */
WalkerPhraseStatus WalkerPhraseUpdate(const WalkerPhraseContext *c,int32_t id)
{
    if(id<=0)return WalkerPhraseValue;
    volatile WalkerQueryRecord *const w=&c->walkers[id];
    Message(w)=0;*c->sharedResult=UINT32_MAX;
    uint32_t current=InvasionRunning(c),value=0;
    Group(w)=0;
    const uint32_t kind=w->type;
    uint8_t state,amount;
    switch(kind){
    case Immigrant:CycleCounter(w,3,0);value=Counter(w);*c->sharedResult=value;break;
    case Emigrant:
        value=Player(c)->sentimentLowMoodCause;
        if(value==1){Group(w)=1;return Commit(c,w,1);}
        if(value==2){Group(w)=1;return Commit(c,w,0);}
        if(value==3){Group(w)=12;return Commit(c,w,2);}
        Group(w)=1;return Commit(c,w,3);
    case Homeless:case Criminal:
        CycleCounter(w,kind==Homeless?2:4,0);value=Counter(w);Group(w)=13;*c->sharedResult=value;break;
    case TombRobber:CycleCounter(w,2,0);value=Counter(w);Group(w)=14;*c->sharedResult=value;break;
    case PlaguedCitizen:Group(w)=8;return Commit(c,w,0);
    case Hunter:return Commit(c,w,w->actionState==HunterActionReturning);
    case FishingBoat:
        state=w->actionState;
        if(state==8 || state==12)return Commit(c,w,2);
        if(state==9 || state==10)return Commit(c,w,0);
        if(state==11 || state==13)return Commit(c,w,1);
        goto existing;
    case Laborer:
        state=w->actionState;
        current=state>=LaborerActionGoingToStorage && state<=LaborerActionWaitingForTeam && state!=LaborerActionReturningToSunTemple && state!=LaborerActionWorkingSunTemple && state!=LaborerActionReturningToMausoleum && state!=LaborerActionWorkingMausoleum && state!=LaborerActionResting;
        if(WalkerPhraseProcessingBlocked(c)!=0)return Commit(c,w,11);
        if(current!=0){Group(w)=14;return Commit(c,w,12);}
        goto existing;
    case SledPuller:Group(w)=14;return Commit(c,w,12);
    case Citizen:{
        const volatile WalkerPhrasePlayer *const p=Player(c);
        if(p->unemploymentRate>5)return Commit(c,w,10);
        if(p->unfilledJobs>5)return Commit(c,w,11);
        goto existing;
    }
    case Lumberjack:case ReedGathererWalker:value=w->actionState==LumberjackActionReturningHome;Group(w)=6;*c->sharedResult=value;break;
    case Bricklayer:value=w->actionState!=BricklayerActionGoingToSite;Group(w)=14;*c->sharedResult=value;break;
    case Carpenter:case StoneMason:case TombArtisan:value=w->actionState!=CarpenterActionGoingToSite;Group(w)=14;*c->sharedResult=value;break;
    case BazaarBuyer:
        state=w->actionState;
        if(state==MarketBuyerActionToSource){Group(w)=6;return Commit(c,w,10);}
        if(state==MarketBuyerActionReturnHome){Group(w)=6;return Commit(c,w,11);}
        goto existing;
    case BazaarTrader:value=w->actionState!=ServiceRoamerActionReturning;Group(w)=6;*c->sharedResult=value;break;
    case DeliveryBoy:CycleCounter(w,3,0);value=Counter(w);Group(w)=6;*c->sharedResult=value;break;
    case DeliveryMan:
        state=w->actionState;
        if(state==CartPusherActionWaiting){
            amount=Amount(w);
            if(amount==2){Group(w)=1;return Commit(c,w,0);}
            if(amount==1)return Commit(c,w,1);
        }else if(state==CartPusherActionToStorageYard || state==CartPusherActionToGranary || state==CartPusherActionToWorkshop){
            if(TargetDistance(c,w)>=25)return Commit(c,w,2);
        }
        goto existing;
    case Warehouseman:
        state=w->actionState;
        if(state==WarehousemanActionIdle){if(Amount(w)==2)return Commit(c,w,1);}
        else if(state==WarehousemanActionDeliver){if(TargetDistance(c,w)>=25)return Commit(c,w,2);}
        goto existing;
    case Docker:
        state=w->actionState;
        if(state==DockerActionToImportYard || state==DockerActionToExportYard){
            if(TargetDistance(c,w)>=25){value=2;Group(w)=6;*c->sharedResult=value;break;}
            value=*c->sharedResult;Group(w)=6;break;
        }
        goto existing;
    case TradeShip:{
        state=w->actionState;
        const uint32_t resource=w->traderRecordId;
        if(state==TradeShipActionLeaving){
            value=c->resources[resource].secondTraderId;
            if(value==0)value=c->resources[resource].firstTraderId;
            value=value!=0?4u:2u;Group(w)=6;*c->sharedResult=value;break;
        }
        if(state==TradeShipActionDocked){
            value=(uint32_t)TradeShipDockActivity(c->walkers,c->buildings,id);
            if(value==1){*c->sharedResult=value;Group(w)=6;}
            else{Group(w)=6;value=value==2?0u:2u;*c->sharedResult=value;}
            break;
        }
        value=3;Group(w)=6;*c->sharedResult=value;break;
    }
    case TradeCaravan:case CaravanDonkey:{
        CycleCounter(w,3,1);state=w->actionState;value=Counter(w);
        const uint32_t resource=w->traderRecordId;
        ++value;*c->sharedResult=value;
        if(state==TradeCaravanActionLeaving){
            uint32_t trade=c->resources[resource].secondTraderId;
            if(trade==0)trade=c->resources[resource].firstTraderId;
            if(trade==0){value=0;Group(w)=6;*c->sharedResult=value;break;}
        }else if(state==TradeCaravanActionTrading){
            int32_t building=w->entertainmentBuildingId;
            uint32_t owner=*c->currentPlayer;
            int32_t trader=w->reserved06e[0];
            if(WalkerPhraseStorageCanExport(c,id,owner,building,trader)!=0){
                value=4;Group(w)=6;*c->sharedResult=value;break;
            }
            building=w->entertainmentBuildingId;owner=*c->currentPlayer;trader=w->reserved06e[0];
            if(WalkerPhraseStorageCanImport(c,id,owner,building,trader)!=0){
                value=3;Group(w)=6;*c->sharedResult=value;break;
            }
            value=*c->sharedResult;
        }
        Group(w)=6;break;
    }
    case FestivalPriest:Group(w)=11;return Commit(c,w,10);
    case Priest:
        value=(uint32_t)BuildingGroupIndex(c->buildings,w->buildingId);
        switch(value){
        case 0:
            if(*c->floodQuality>=60 || *c->hasFloodplain==0)goto existing;
            value=11;*c->sharedResult=value;Group(w)=13;break;
        case 1:
            if(Player(c)->kingdomRating>=20)goto existing;
            Group(w)=5;return Commit(c,w,11);
        case 2:
            if(Player(c)->unfilledJobs<=10)goto existing;
            Group(w)=1;return Commit(c,w,11);
        case 3:
            if(current==0)goto existing;
            Group(w)=2;return Commit(c,w,11);
        case 4:{
            if(TempleUpgradePresent(c->buildings,w->buildingId,2)){Group(w)=8;return Commit(c,w,13);}
            const volatile WalkerPhrasePlayer *const p=Player(c);
            if(p->happiness<60){value=11;*c->sharedResult=value;Group(w)=13;break;}
            if(p->averageEntertainment>=60)goto existing;
            Group(w)=10;return Commit(c,w,12);
        }
        default:goto existing;
        }
        Message(w)=(uint8_t)value;return WalkerPhraseValue;
    case PhysicianWalker:case Embalmer:
        if(Player(c)->healthRating>=(kind==PhysicianWalker?40:30))goto existing;
        Group(w)=8;return Commit(c,w,10);
    case Herbalist:
        amount=Amount(w);Group(w)=8;
        value=(uint32_t)amount>800u?2u:1u;*c->sharedResult=value;break;
    case Fireman:
        CycleCounter(w,13,0);
        if(w->actionState!=FiremanActionDousing)goto existing;
        value=Counter(w);*c->sharedResult=value;break;
    case Architect:
        amount=Amount(w);return Commit(c,w,(uint32_t)amount>=600u?11u:10u);
    case Constable:{
        CycleCounter(w,4,0);
        if(w->actionState==WalkerActionFighting){
            const uint8_t first=c->walkers[w->targetWalkerId].type;
            if(first==Criminal){value=13;*c->sharedResult=value;Group(w)=13;break;}
            const uint8_t second=c->walkers[w->targetId084].type;
            if(second==Criminal || first==Protester || second==Protester){value=13;*c->sharedResult=value;Group(w)=13;break;}
            value=Counter(w)+14u;*c->sharedResult=value;break;
        }
        amount=Amount(w);
        if((uint32_t)amount>=500u){value=12;*c->sharedResult=value;Group(w)=13;break;}
        if(amount<100)return Commit(c,w,10);
        value=11;*c->sharedResult=value;Group(w)=13;break;
    }
    case TaxCollectorWalker:{
        int32_t percentage;
        const WalkerPhraseStatus status=EmploymentPercent(Player(c),&percentage);
        if(status!=WalkerPhraseValue)return status;
        if(percentage<50){value=10;Group(w)=12;*c->sharedResult=value;break;}
        amount=Amount(w);
        if(amount>=7){value=11;Group(w)=12;*c->sharedResult=value;break;}
        if(amount>=1){value=12;*c->sharedResult=value;Group(w)=12;break;}
        value=*c->sharedResult;Group(w)=12;break;
    }
    case Magistrate:
        if(Player(c)->reservedWaitFlag!=0)return Commit(c,w,11);
        amount=Amount(w);
        if((uint32_t)amount>=500u){value=14;*c->sharedResult=value;Group(w)=13;break;}
        if(amount>=100){value=13;*c->sharedResult=value;Group(w)=13;break;}
        return Commit(c,w,12);
    case Warship:{
        const volatile WalkerPhrasePlayer *const p=Player(c);
        value=p->enemyPresenceTicks;
        if(value!=0){
            if(w->actionState==WarshipActionHunting){value=0;Group(w)=3;*c->sharedResult=value;break;}
            if(w->actionState==WarshipActionEvading){value=1;Group(w)=3;*c->sharedResult=value;break;}
        }
        if(p->boatsOut!=0){
            state=w->actionState;
            if(state!=WarshipActionHunting && state!=WarshipActionEvading){value=2;Group(w)=3;*c->sharedResult=value;break;}
        }
        value=current!=0?3u:4u;Group(w)=3;*c->sharedResult=value;break;
    }
    case Transport:{
        const volatile WalkerPhrasePlayer *const p=Player(c);
        value=p->enemyPresenceTicks;
        if(value!=0 && w->actionState==TransportShipActionEvading){value=0;Group(w)=3;*c->sharedResult=value;break;}
        if(p->boatsOut!=0){value=1;Group(w)=3;*c->sharedResult=value;break;}
        value=current!=0?2u:3u;Group(w)=3;*c->sharedResult=value;break;
    }
    case Sentry:
        value=Player(c)->enemyPresenceTicks;
        if(value==0){Group(w)=2;return Commit(c,w,value);}
        if(current!=0){Group(w)=2;return Commit(c,w,1);}
        if((int32_t)value<=10){Group(w)=2;return Commit(c,w,2);}
        if((int32_t)value<=30){Group(w)=2;return Commit(c,w,3);}
        goto existing;
    case Juggler:case Musician:case Dancer:case SenetPlayer:case Teacher:case Librarian:case DentistWalker:case Scribe:case WaterCarrier:case Zookeeper:
        goto existing;
    default:
        Message(w)=255;*c->sharedResult=UINT32_MAX;return WalkerPhraseValue;
    }
    return Finish(c,w,value);
existing:
    return Finish(c,w,*c->sharedResult);
}
