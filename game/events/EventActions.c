#include "events/EventActions.h"
#include "building/BuildingTypeIds.h"
#include "ui/MessageIds.h"

enum {
    FlagChainOnly = 1, FlagFired = 4, FlagByFavour = 0x10,
      
    TradeProblemMonths = 48, TradeLow = 15, TradeMedium = 25,
    TradeHigh = 40, WagesMax = 45, WagesMin = 5,
    PriceFloorBuy = 2, ReminderMonths = 6, OverdueMonths = 24,
    IgnoredPenalty = 3, RequestBlock = 18, ReturnEarlyMonths = 2,
    DefaultTravelMonths = 12, FloodBetter = 100,
    TutorialPotteryRequest = 8, ClimateLandPhrases = 2,
    UnitsPerLoad = 100,
    PNone = 0, PFirst = 1, PSecond = 2, PMonths = 6, PText = 8,
    StatusFell = 0, StatusConquered = 1, StatusNewRoute = 2,
    StatusLostRoute = 3, StatusUnderSiege = 4,
    MessageCitySaved = 0, MessageBattleWon = 1, MessageSubtypes = 4,
    CityOurs = 0, CityPharaohTrading = 1, CityPharaoh = 2,
    CityEgyptianTrading = 3, CityEgyptian = 4,
    CityForeignTrading = 5, CityForeign = 6
};

/* Phrase pairs {PNone, PFirst} of the announcement payloads. */
enum {
    PhraseReputationIncrease = 0xC0, PhraseReputationDecrease = 0xC4,
    PhrasePriceIncrease = 0xC8, PhrasePriceDecrease = 0xCC,
    PhraseDemandIncrease = 0xD0, PhraseDemandDecrease = 0xD4,
    PhraseSeaTradeProblem = 0xDC, PhraseLandTradeProblem = 0xE0,
    PhraseLandTradeProblemOther = 0xF4,
    PhraseWageIncrease = 0xE4, PhraseWageDecrease = 0xE8,
    PhraseContaminatedWater = 0xEC, PhraseGoldMineCollapse = 0xF0
};

static uint8_t *PlayerCell(const EventActionContext *c, int32_t offset)
{
    return c->players + *c->currentPlayer * EventPlayerRecordSize +
        offset;
}

static int32_t *PlayerInt(const EventActionContext *c, int32_t offset)
{
    return (int32_t *)PlayerCell(c, offset);
}

static int16_t *PlayerShort(const EventActionContext *c, int32_t offset)
{
    return (int16_t *)PlayerCell(c, offset);
}

static int32_t PlayerStored(const EventActionContext *c, int32_t resource)
{
    return PlayerInt(c, EventPlayerStored)[resource];
}

static bool Due(EventActionContext *c, const ScenarioEvent *e)
{
    return c->isDue(c->userData, e, 0);
}

static void Popup(EventActionContext *c, int32_t type, int32_t p1,
    int32_t p2, const int16_t *phrases)
{
    *c->eventPopup = 1;
    c->postMessage(c->userData, type, p1, p2, phrases, 0);
}

/* p[PNone] = first, p[PFirst] = first - 1, then the event's text. */
static void Announce(EventActionContext *c, const ScenarioEvent *e,
    int16_t p[16], int32_t first)
{
    p[PFirst] = (int16_t)(first - 1);
    p[PNone] = (int16_t)first;
    p[PText] = c->announcementText(c->userData, e);
    c->buildPayload(c->userData, e, p);
}

static void Chain(EventActionContext *c, ScenarioEvent *e,
    int32_t target, int32_t action)
{
    if (c->isChainTarget(c->userData, e, target)) {
        c->chainEvent(c->userData, e, target,
            c->reasonPhrase(c->userData, e, action));
    }
}

static void ChainDone(EventActionContext *c, ScenarioEvent *e)
{
    Chain(c, e, e->onCompleted, 0);
}

static int32_t RequestMessage(const ScenarioEvent *e)
{
    if (e->subtype == RequestFestival) return MessageFestivalRequest;
    if (e->subtype == RequestConstruction) return MessageConstructionRequest;
    if (e->subtype == RequestFamine) return MessageFamine;
    return MessageRequest;
}

static int32_t RequestPhrase(const ScenarioEvent *e, int32_t base,
    int16_t *phrase)
{
    static const int8_t blocks[RequestSubtypeCount] =
        { 0, -1, -1, 1, 2, 3, 4 };
    if (e->subtype >= RequestSubtypeCount || blocks[e->subtype] < 0)
        return 0;
    *phrase = (int16_t)(base - (e->senderFaction != 0u) +
        RequestBlock * blocks[e->subtype]);
    return 1;
}

static bool StartsNow(const EventActionContext *c,
    const ScenarioEvent *e)
{
    return (e->flags & (FlagChainOnly | FlagByFavour)) == 0u &&
        *c->currentYear == e->yearRuntimeValue + *c->scenarioStartYear &&
        *c->currentMonth == e->month;
}

static bool CanComply(const EventActionContext *c,
    const ScenarioEvent *e)
{
    if (e->itemRuntimeValue == Deben)
        return *PlayerInt(c, EventPlayerTreasury) >= e->amountRuntimeValue;
    return PlayerStored(c, e->itemRuntimeValue) >=
        e->amountRuntimeValue * UnitsPerLoad;
}

static void CheckCompliance(EventActionContext *c,
    ScenarioEvent *e, int16_t p[16])
{
    uint8_t trouble;
    if (e->canComplyShown != 0u || !CanComply(c, e)) return;
    trouble = (uint8_t)(e->subtype == RequestCityInTrouble);
    e->canComplyShown = 1;
    *c->eventPopup = 1;
    p[PMonths] = e->monthsLeft;
    if (e->itemRuntimeValue == Deben) {
        p[PNone] = p[PSecond] = p[PFirst] = -1;
        c->postMessage(c->userData, MessageCompliancePossibleDebens, e->id, 0, p, trouble);
    } else {
        *c->currentRequest = e->id;
        p[PNone] = p[PSecond] = p[PFirst] = -1;
        c->postMessage(c->userData, MessageCompliancePossibleStorageYards, e->id, 0, p, trouble);
    }
}

static void RequestActive(EventActionContext *c,
    ScenarioEvent *e, int16_t p[16], int32_t type)
{
    int16_t months = --e->monthsLeft;
    if (e->state == RequestNormal) {
        if (months == ReminderMonths) {
            *c->eventPopup = 1;
            p[PMonths] = months;
            (void)RequestPhrase(e, 41, &p[PNone]);
            c->postMessage(c->userData, type, e->id, 0, p, 0);
        } else if (months <= 0) {
            *c->eventPopup = 1;
            (void)RequestPhrase(e, 43, &p[PNone]);
            e->monthsLeft = OverdueMonths;
            p[PMonths] = OverdueMonths;
            e->state = RequestOverdue;
            c->postMessage(c->userData, MessageRequest, e->id, 0, p, 0);
            c->changeKingdom(c->userData, -IgnoredPenalty);
            *PlayerInt(c, EventPlayerIgnoredRequestPenalty) =
                IgnoredPenalty;
        }
    } else if (e->state == RequestOverdue && months <= 0) {
        Chain(c, e, e->onRefusal, 1);
        e->state = RequestIgnored;
        e->isActive = 0;
    }
    CheckCompliance(c, e, p);
}

static void LocalRequestDispatched(EventActionContext *c,
    ScenarioEvent *e)
{
    if (--e->monthsLeft > 0) return;
    *c->eventPopup = 1;
    if (e->state == RequestDispatched) Chain(c, e, e->onCompleted, 0);
    else Chain(c, e, e->onTooLate, 2);
    e->state = RequestFinished;
    e->isActive = 0;
    e->flags |= FlagFired;
}

static void RequestStart(EventActionContext *c, ScenarioEvent *e,
    int16_t p[16], int32_t type)
{
    e->isActive = 1;
    if (CanComply(c, e)) e->canComplyShown = 1;
    e->monthsLeft = e->monthsInitial;
    *c->eventPopup = 1;
    (void)RequestPhrase(e, 39, &p[PNone]);
    c->postMessage(c->userData, type, e->id, 0, p, 0);
    /* The tutorial flag callee also marks the pottery tutorial as set. */
    if (*c->potteryTutorialSet == 0u &&
        *c->missionId == *c->potteryTutorialMission &&
        e->type == EventRequest &&
        e->itemRuntimeValue == Pottery && *c->customScenario == 0)
        c->setTutorialFlag(c->userData, TutorialPotteryRequest);
}

static void TroopsReturning(EventActionContext *c,
    ScenarioEvent *e)
{
    int32_t type;
    if (--e->monthsLeft >= 1) return;
    type = e->state == RequestTroopsReturn ?
        MessageHeroesReturn : MessageCompanyReturns;
    Popup(c, type, 0, *PlayerInt(c, EventPlayerExitPoint), NULL);
    c->recallLegions(c->userData, e->id);
    e->state = RequestFinished;
    e->isActive = 0;
}

static void TroopsMonthsUp(EventActionContext *c,
    ScenarioEvent *e)
{
    int16_t left;
    *c->eventPopup = 1;
    if (e->state == RequestNormal) {
        Chain(c, e, e->onRefusal, 1);
        e->state = RequestFinished; e->isActive = 0; return;
    }
    if (e->state != RequestReceived) {
        e->state = RequestFinished; e->isActive = 0; return;
    }
    if (e->monthsLeft > ReturnEarlyMonths) {
        Chain(c, e, e->onTooLate, 2);
        e->state = RequestTroopsReturnTooLate;
        left = (int16_t)(c->travelMonths(c->userData, e) - e->monthsLeft);
    } else if (c->troopsDispatched(c->userData, e->id) != 0) {
        Chain(c, e, e->onCompleted, 0);
        e->state = RequestTroopsReturn;
        left = (int16_t)c->travelMonths(c->userData, e);
    } else {
        Chain(c, e, e->onDefeat, 3);
        e->state = RequestFinished; e->isActive = 0; return;
    }
    e->monthsLeft = left < 1 ? 1 : left;
}

static void TroopsWaiting(EventActionContext *c,
    ScenarioEvent *e, int16_t p[16], int32_t type, int32_t months)
{
    int16_t block = e->subtype != RequestTroops ? RequestBlock : 0;
    int32_t pharaoh = e->senderFaction != 0u;
    int32_t travel, ahead;
    p[PMonths] = (int16_t)c->monthsUntilDue(c->userData, e);
    if (e->isActive == 0u) {
        if (!StartsNow(c, e)) return;
        e->isActive = 1; e->monthsLeft = e->monthsInitial;
        *c->eventPopup = 1;
        p[PNone] = (int16_t)(block + (pharaoh ? 2 : 3));
        c->postMessage(c->userData, type, e->id, 0, p, 0);
        return;
    }
    travel = c->travelMonths(c->userData, e);
    if (travel <= 0) travel = DefaultTravelMonths;
    ahead = months - travel;
    if (ahead == e->monthsMargin) p[PNone] = (int16_t)(block + (pharaoh ? 4 : 5));
    else if (ahead == e->coin) p[PNone] = (int16_t)(block + (pharaoh ? 6 : 7));
    else return;
    c->postMessage(c->userData, MessageRequest, e->id, 0, p, 0);
}

static void Plague(EventActionContext *c, ScenarioEvent *e,
    void (*effect)(void *), void (*amountEffect)(void *, int32_t),
    int32_t message, bool effectAfterMessage)
{
    if (!Due(c, e)) return;
    e->flags |= FlagFired;
    if (!effectAfterMessage) {
        if (effect != NULL) effect(c->userData);
        else amountEffect(c->userData, e->amountRuntimeValue);
    }
    Popup(c, message, 0, 0, NULL);
    if (effectAfterMessage) effect(c->userData);
    ChainDone(c, e);
}

void EventProcessReputationIncrease(EventActionContext *c,
    ScenarioEvent *e)
{
    ScenarioEvent *parent;
    int16_t p[16];
    int32_t parameter;
    if (!Due(c, e)) return;
    parent = c->eventById(c->userData, e->parentId);
    parameter = e->id;
    Announce(c, e, p, PhraseReputationIncrease);
    if (parent != NULL) parameter = parent->id;
    Popup(c, MessageTextTemplate, parameter, 0, p);
    c->changeKingdom(c->userData, e->amountRuntimeValue);
    e->flags |= FlagFired; e->isActive = 0;
    ChainDone(c, e);
}

void EventProcessReputationDecrease(EventActionContext *c,
    ScenarioEvent *e)
{
    int16_t p[16];
    if (!Due(c, e)) return;
    Announce(c, e, p, PhraseReputationDecrease);
    Popup(c, MessageTextTemplate, e->id, 0, p);
    c->changeKingdom(c->userData, -e->amountRuntimeValue);
    *PlayerInt(c, EventPlayerIgnoredRequestPenalty) =
        e->amountRuntimeValue;
    e->flags |= FlagFired; e->isActive = 0;
    ChainDone(c, e);
}

void EventProcessTroopsRequest(EventActionContext *c,
    ScenarioEvent *e)
{
    int16_t p[16];
    int32_t cityAsks, type, months;
    if (e->state == RequestFinished) return;
    cityAsks = e->subtype == RequestTroops;
    p[PFirst] = (int16_t)(e->senderFaction != 0u ?
        (cityAsks ? 0 : RequestBlock) :
        (cityAsks ? 1 : RequestBlock + 1));
    p[PText] = c->announcementText(c->userData, e);
    type = cityAsks ? MessageTradeCityUnderSiege : MessageMilitaryRequest;
    c->buildPayload(c->userData, e, p);
    months = c->monthsRemaining(c->userData, e);
    if (months == 0) { TroopsMonthsUp(c, e); return; }
    if (e->state == RequestNormal) TroopsWaiting(c, e, p, type, months);
    else if (e->state == RequestReceived) {
        if (--e->monthsLeft < 1) e->monthsLeft = 1;
    } else if (e->state == RequestTroopsReturn ||
        e->state == RequestTroopsReturnTooLate) TroopsReturning(c, e);
}

void EventProcessRequest(EventActionContext *c,
    ScenarioEvent *e)
{
    int16_t p[16];
    int32_t type;
    if (e->itemRuntimeValue == Troops) {
        EventProcessTroopsRequest(c, e); return;
    }
    if (e->state == RequestFinished || e->state == RequestIgnored)
        return;
    type = RequestMessage(e);
    (void)RequestPhrase(e, 37, &p[PFirst]);
    p[PText] = c->announcementText(c->userData, e);
    c->buildPayload(c->userData, e, p);
    if (e->state == RequestDispatched ||
        e->state == RequestDispatchedLate) LocalRequestDispatched(c, e);
    else if (e->isActive != 0u) RequestActive(c, e, p, type);
    else if (StartsNow(c, e)) RequestStart(c, e, p, type);
}

static int32_t *RouteLimit(const EventActionContext *c,
    const ScenarioEvent *e)
{
    return &c->tradeRouteLimits[e->routeRuntimeValue *
        EmpireResourceCount + e->itemRuntimeValue];
}

static int32_t RaisedLimit(int32_t limit)
{
    return limit >= TradeMedium ? TradeHigh :
        (limit < TradeLow ? TradeLow : TradeMedium);
}

static int32_t LoweredLimit(int32_t limit)
{
    return limit > TradeMedium ? TradeMedium :
        (limit <= TradeLow ? 0 : TradeLow);
}

static void DemandMessage(EventActionContext *c, ScenarioEvent *e,
    int32_t phrase, int32_t message)
{
    int16_t p[16];
    if (c->tradeRouteOpen(c->userData, e->routeRuntimeValue) == 0) return;
    Announce(c, e, p, phrase);
    Popup(c, message, c->cityForTradeRoute(c->userData, e->routeRuntimeValue),
        e->itemRuntimeValue, p);
}

void EventProcessDemandIncrease(EventActionContext *c,
    ScenarioEvent *e)
{
    int32_t *limit;
    if (!Due(c, e)) return;
    e->flags |= FlagFired;
    limit = RouteLimit(c, e);
    if (*limit < TradeHigh) {
        *limit = RaisedLimit(*limit);
        DemandMessage(c, e, PhraseDemandIncrease, MessageTradeIncreasesWithCity);
    }
    ChainDone(c, e);
}

void EventProcessDemandDecrease(EventActionContext *c,
    ScenarioEvent *e)
{
    int32_t *limit;
    if (!Due(c, e)) return;
    e->flags |= FlagFired;
    limit = RouteLimit(c, e);
    if (*limit > 0) {
        *limit = LoweredLimit(*limit);
        c->tradeStatusUpdate(c->userData, e->itemRuntimeValue);
        DemandMessage(c, e, PhraseDemandDecrease, MessageTradeDecreasesWithCity);
    }
    ChainDone(c, e);
}

void EventProcessPriceIncrease(EventActionContext *c,
    ScenarioEvent *e)
{
    int32_t *row;
    int16_t p[16];
    if (!Due(c, e)) return;
    e->flags |= FlagFired;
    row = &c->tradePrices[e->itemRuntimeValue * 2];
    row[0] += e->amountRuntimeValue;
    row[1] += e->amountRuntimeValue;
    Announce(c, e, p, PhrasePriceIncrease);
    Popup(c, MessagePriceIncrease, e->amountRuntimeValue,
        e->itemRuntimeValue, p);
    ChainDone(c, e);
}

void EventProcessPriceDecrease(EventActionContext *c,
    ScenarioEvent *e)
{
    int32_t *row;
    int16_t p[16];
    if (!Due(c, e)) return;
    e->flags |= FlagFired;
    row = &c->tradePrices[e->itemRuntimeValue * 2];
    if (row[1] <= 0) return;
    if (row[1] > e->amountRuntimeValue) {
        row[0] -= e->amountRuntimeValue; row[1] -= e->amountRuntimeValue;
    } else { row[0] = PriceFloorBuy; row[1] = 0; }
    Announce(c, e, p, PhrasePriceDecrease);
    Popup(c, MessagePriceDecrease, e->amountRuntimeValue,
        e->itemRuntimeValue, p);
    ChainDone(c, e);
}

static void TradeProblem(EventActionContext *c, ScenarioEvent *e,
    bool sea)
{
    int16_t p[16];
    int32_t phrase;
    if (!Due(c, e)) return;
    e->flags |= FlagFired;
    if (*PlayerShort(c, sea ? EventPlayerSeaRoutes :
            EventPlayerLandRoutes) > 0) {
        *PlayerShort(c, sea ? EventPlayerSeaTradeProblem :
            EventPlayerLandTradeProblem) = TradeProblemMonths;
        *c->eventPopup = 1;
        phrase = sea ? PhraseSeaTradeProblem :
            (*c->climate == ClimateLandPhrases ? PhraseLandTradeProblem :
                PhraseLandTradeProblemOther);
        Announce(c, e, p, phrase);
        c->postMessage(c->userData, sea ? MessageSeaTradeProblem : MessageLandTradeProblem,
            0, 0, p, 0);
    }
    ChainDone(c, e);
}

void EventProcessSeaTradeProblem(EventActionContext *c,
    ScenarioEvent *e) { TradeProblem(c, e, true); }
void EventProcessLandTradeProblem(EventActionContext *c,
    ScenarioEvent *e) { TradeProblem(c, e, false); }

static void WageChange(EventActionContext *c, ScenarioEvent *e,
    bool increase)
{
    int32_t *wagesCell;
    int32_t bonus, wages;
    int16_t p[16];
    if (!Due(c, e)) return;
    e->flags |= FlagFired;
    bonus = c->templeWageBonus(c->userData);
    wagesCell = PlayerInt(c, EventPlayerWagesKingdom);
    wages = *wagesCell +
        (increase ? e->amountRuntimeValue : -e->amountRuntimeValue);
    if ((increase && bonus + wages <= WagesMax) ||
        (!increase && bonus + wages >= WagesMin)) {
        *wagesCell = wages;
        Announce(c, e, p, increase ? PhraseWageIncrease : PhraseWageDecrease);
        Popup(c, increase ? MessagePharaohRaisesWages : MessagePharaohLowersWages, 0, 0, p);
    }
    ChainDone(c, e);
}

void EventProcessWageIncrease(EventActionContext *c,
    ScenarioEvent *e) { WageChange(c, e, true); }
void EventProcessWageDecrease(EventActionContext *c,
    ScenarioEvent *e) { WageChange(c, e, false); }

void EventProcessContaminatedWater(EventActionContext *c,
    ScenarioEvent *e)
{
    int32_t health;
    int16_t p[16];
    if (!Due(c, e)) return;
    e->flags |= FlagFired;
    health = *PlayerInt(c, EventPlayerHealth);
    c->changeHealth(c->userData, health > 80 ? -50 : (health > 60 ? -40 : -25));
    Announce(c, e, p, PhraseContaminatedWater);
    Popup(c, MessageContaminatedWater, 0, 0, p);
    ChainDone(c, e);
}

void EventProcessGoldMineCollapse(EventActionContext *c,
    ScenarioEvent *e)
{
    int32_t grid;
    int16_t p[16];
    if (!Due(c, e)) return;
    e->flags |= FlagFired;
    grid = c->destroyFirstBuilding(c->userData, GoldMine);
    if (grid != 0) {
        Announce(c, e, p, PhraseGoldMineCollapse);
        Popup(c, MessageGoldMineCollapse, 0, grid, p);
    }
    ChainDone(c, e);
}

void EventProcessClayPitFlood(EventActionContext *c,
    ScenarioEvent *e)
{
    int32_t grid;
    if (!Due(c, e)) return;
    e->flags |= FlagFired;
    grid = c->destroyFirstBuilding(c->userData, ClayPit);
    if (grid != 0) Popup(c, MessageFloodedClayPit, 0, grid, NULL);
    ChainDone(c, e);
}

void EventProcessLocusts(EventActionContext *c,
    ScenarioEvent *e)
{ Plague(c, e, c->startLocusts, NULL, MessagePlagueOfLocusts, false); }
void EventProcessFrogs(EventActionContext *c,
    ScenarioEvent *e)
{ Plague(c, e, NULL, c->frogPlague, MessagePlagueOfFrogs, false); }
void EventProcessHailstorm(EventActionContext *c,
    ScenarioEvent *e)
{ Plague(c, e, c->hailstorm, NULL, MessageHailstorm, true); }
void EventProcessBloodRiver(EventActionContext *c,
    ScenarioEvent *e)
{ Plague(c, e, NULL, c->bloodRiver, MessageRiverOfBlood, false); }
void EventProcessCrimeWave(EventActionContext *c,
    ScenarioEvent *e)
{ Plague(c, e, NULL, c->crimeWave, MessageCrimeWave, false); }
void EventProcessMummies(EventActionContext *c,
    ScenarioEvent *e)
{ Plague(c, e, NULL, c->mummies, MessageMummyAttacks, false); }

static int32_t NewCityType(int32_t subtype, int32_t type)
{
    switch (subtype) {
        case StatusFell:
            if (type == CityEgyptianTrading) return CityForeignTrading;
            return type == CityEgyptian ? CityForeign : -1;
        case StatusConquered:
            if (type == CityForeignTrading) return CityEgyptianTrading;
            return type == CityForeign ? CityEgyptian : -1;
        case StatusNewRoute:
            if (type == CityForeign) return CityForeignTrading;
            if (type == CityEgyptian) return CityEgyptianTrading;
            return type == CityPharaoh ? CityPharaohTrading : -1;
        case StatusLostRoute:
        case StatusUnderSiege:
            if (type == CityForeignTrading) return CityForeign;
            if (type == CityEgyptianTrading) return CityEgyptian;
            return type == CityPharaohTrading ? CityPharaoh : -1;
        default: return -1;
    }
}

static bool CityTrades(int32_t type)
{
    return type == CityOurs || type == CityPharaohTrading ||
        type == CityEgyptianTrading || type == CityForeignTrading;
}

/* Resource 0 (none) keeps its trade flags. */
static void SetCityType(EventActionContext *c, int32_t cityId,
    int32_t objectId, int32_t type, bool closesRoute)
{
    EmpireCityRecord *city = &c->cities[cityId];
    EmpireObjectRecord *object = &c->objects[objectId];
    int32_t resource;
    object->cityType = (uint8_t)type;
    object->imageId = c->objectCityImage(c->userData, objectId);
    city->kind = object->cityType;
    if (closesRoute) city->isOpen = 0;
    for (resource = Grain; resource < EmpireResourceCount; ++resource) {
        city->sells[resource] = 0; city->buys[resource] = 0;
        if (CityTrades(city->kind)) {
            if (c->objectSellsResource(c->userData, objectId, resource) != 0)
                city->sells[resource] = 1;
            if (c->objectBuysResource(c->userData, objectId, resource) != 0)
                city->buys[resource] = 1;
        }
        c->tradeStatusUpdate(c->userData, resource);
    }
}

static int32_t CityStatusMessage(int32_t subtype)
{
    if (subtype == StatusFell) return MessageEgyptianCityFalls;
    if (subtype == StatusConquered) return MessageForeignCityConquered;
    return MessageTextTemplate;
}

void EventProcessCityStatusChange(EventActionContext *c,
    ScenarioEvent *e)
{
    int32_t cityId, objectId, type;
    int16_t p[16];
    if (!Due(c, e)) return;
    e->flags |= FlagFired;
    cityId = c->cityForTradeRoute(c->userData, e->routeRuntimeValue);
    if (cityId != 0) {
        objectId = c->cities[cityId].mapObject;
        type = NewCityType(e->subtype, c->objects[objectId].cityType);
        if (type >= 0) {
            p[PFirst] = (int16_t)(126 + 4 * e->subtype);
            p[PNone] = (int16_t)(127 + 4 * e->subtype);
            p[PText] = c->announcementText(c->userData, e);
            c->buildPayload(c->userData, e, p);
            SetCityType(c, cityId, objectId, type,
                e->subtype == StatusLostRoute || e->subtype == StatusUnderSiege);
            Popup(c, CityStatusMessage(e->subtype), 0, 0, p);
        }
    }
    ChainDone(c, e);
}

static int32_t GeneralMessageType(const ScenarioEvent *e)
{
    if (e->subtype == MessageCitySaved) return MessageEgyptianCitySaved;
    if (e->subtype == MessageBattleWon) return MessagePharaohArmyMonthsAwayWon;
    return MessageTextTemplate;
}

void EventProcessMessage(EventActionContext *c,
    ScenarioEvent *e)
{
    int16_t p[16];
    if (!Due(c, e)) return;
    e->flags |= FlagFired;
    *c->eventPopup = 1;
    if (e->subtype < MessageSubtypes) {
        p[PFirst] = (int16_t)(146 + 4 * e->subtype);
        p[PNone] = (int16_t)(147 + 4 * e->subtype);
        p[PText] = c->announcementText(c->userData, e);
    } else p[PNone] = p[PFirst] = p[PText] = -1;
    c->buildPayload(c->userData, e, p);
    c->postMessage(c->userData, GeneralMessageType(e), 0, 0, p, 0);
    ChainDone(c, e);
}

void EventInvasionCalledOff(ScenarioEvent *e)
{
    e->isActive = 0;
    e->flags |= FlagFired;
}

void EventProcess(EventActionContext *c, ScenarioEvent *e)
{
    switch (e->type) {
        case EventRequest: EventProcessRequest(c, e); break;
        case EventSeaTradeProblem: EventProcessSeaTradeProblem(c, e); break;
        case EventLandTradeProblem: EventProcessLandTradeProblem(c, e); break;
        case EventWageIncrease: EventProcessWageIncrease(c, e); break;
        case EventWageDecrease: EventProcessWageDecrease(c, e); break;
        case EventContaminatedWater: EventProcessContaminatedWater(c, e); break;
        case EventGoldMineCollapse: EventProcessGoldMineCollapse(c, e); break;
        case EventClayPitFlood: EventProcessClayPitFlood(c, e); break;
        case EventDemandIncrease: EventProcessDemandIncrease(c, e); break;
        case EventDemandDecrease: EventProcessDemandDecrease(c, e); break;
        case EventPriceIncrease: EventProcessPriceIncrease(c, e); break;
        case EventPriceDecrease: EventProcessPriceDecrease(c, e); break;
        case EventReputationIncrease: EventProcessReputationIncrease(c, e); break;
        case EventReputationDecrease: EventProcessReputationDecrease(c, e); break;
        case EventCityStatusChange: EventProcessCityStatusChange(c, e); break;
        case EventMessage: EventProcessMessage(c, e); break;
        case EventFloodWorse: c->processFlood(c->userData, e, 0); break;
        case EventFloodBetter: c->processFlood(c->userData, e, FloodBetter); break;
        case EventGiftFromPharaoh: c->processGift(c->userData, e); break;
        case EventLocusts: EventProcessLocusts(c, e); break;
        case EventFrogs: EventProcessFrogs(c, e); break;
        case EventHailstorm: EventProcessHailstorm(c, e); break;
        case EventBloodRiver: EventProcessBloodRiver(c, e); break;
        case EventCrimeWave: EventProcessCrimeWave(c, e); break;
        case EventMummy: EventProcessMummies(c, e); break;
        default: break; /* revolt and change of pharaoh end in a no-op */
    }
}
