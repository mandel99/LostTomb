#pragma once

#include "commerce/ResourceIds.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "commerce/EmpireQueries.h"
#include "runtime/EventReasonPhrases.h"
#include "runtime/RandomGenerator.h"

enum EventKind {
    EventNone = 0,
    EventRequest = 1,
    EventInvasion = 2,
    EventEarthquake = 3,
    EventRevolt = 4,
    EventChangePharaoh = 5,
    EventSeaTradeProblem = 6,
    EventLandTradeProblem = 7,
    EventWageIncrease = 8,
    EventWageDecrease = 9,
    EventContaminatedWater = 10,
    EventGoldMineCollapse = 11,
    EventClayPitFlood = 12,
    EventDemandIncrease = 13,
    EventDemandDecrease = 14,
    EventPriceIncrease = 15,
    EventPriceDecrease = 16,
    EventReputationIncrease = 17,
    EventReputationDecrease = 18,
    EventCityStatusChange = 19,
    EventMessage = 20,
    EventFloodWorse = 21,
    EventFloodBetter = 22,
    EventGiftFromPharaoh = 23,
    EventLocusts = 24,
    EventFrogs = 25,
    EventHailstorm = 26,
    EventBloodRiver = 27,
    EventCrimeWave = 28,
    EventMummy = 29,
    EventTypeCount = 30
};

/* ScenarioEvent.flags; an event without any happens once, in its own year. */
enum ScenarioEventFlags {
    EventFlagChainOnly = 1,  /* happens only when another event leads to it */
    EventFlagRecurring = 2,  /* happens every year */
    EventFlagFired = 4,
    EventFlagFollowUp = 8,   /* a copy made by another event, reusable when over */
    EventFlagByFavour = 0x10 /* happens when the kingdom rating is low */
};

enum {
    ResourceMinFood = 1,
    ResourceMaxFood = 9
};

enum EventQueryLimits {
    RequestSubtypeCount = 7,
    EventReasonGroupCount = 54,
    EventReasonColumnCount = 36
};

typedef struct ScenarioValue {
    int16_t value;
    int16_t fixed;
    int16_t min;
    int16_t max;
} ScenarioValue;

void ScenarioValuePackRange(ScenarioValue *value,
    int16_t fixed, int16_t minimum, int16_t maximum);

typedef struct ScenarioEarthquakeData {
    int16_t duration;
    int16_t delay;
    int16_t ticks;
    int16_t locations[8];
} ScenarioEarthquakeData;

typedef struct ScenarioInvasionData {
    int16_t firstFormationId;
    int16_t homeX;
    int16_t homeY;
    int16_t layout;
    int16_t destinationX;
    int16_t destinationY;
    int16_t destinationBuildingId;
    int16_t formationCount;
    int16_t ignoreSoldiers;
    uint8_t reserved[4];
} ScenarioInvasionData;

typedef struct ScenarioEvent {
    int16_t id;
    uint8_t type;
    uint8_t month;
    union {
        ScenarioValue item;
        struct {
            int16_t itemRuntimeValue;
            int16_t itemValue;
            int16_t itemMin;
            int16_t itemMax;
        };
    };
    union {
        ScenarioValue amount;
        struct {
            int16_t amountRuntimeValue;
            int16_t amountValue;
            int16_t amountMin;
            int16_t amountMax;
        };
    };
    union {
        ScenarioValue year;
        struct {
            int16_t yearRuntimeValue;
            int16_t yearValue;
            int16_t yearMin;
            int16_t yearMax;
        };
    };
    union {
        ScenarioValue route;
        struct {
            int16_t routeRuntimeValue;
            int16_t routeValue;
            int16_t routeMin;
            int16_t routeMax;
        };
    };
    int16_t onCompleted;
    int16_t onRefusal;
    uint32_t flags;
    int16_t monthsInitial;
    int16_t monthsLeft;
    int16_t state;
    uint8_t isActive;
    uint8_t canComplyShown;
    int16_t parentId;
    union { uint8_t phraseVariant; uint8_t invasionShipCount; /* ships an invasion by sea sends */ };
    uint8_t parentPhraseVariant;
    int16_t attackTarget;
    union {
        ScenarioEarthquakeData earthquake;
        ScenarioInvasionData invasionData;
    } data;
    int16_t earthquakeStep;
    int16_t onTooLate;
    int16_t onDefeat;
    uint8_t senderFaction;
    uint8_t invasionWarningsShown;
    union {
        ScenarioValue invasion;
        ScenarioValue requestRoute; /* route of a type-2 request event */
    };
    uint8_t subtype;
    uint8_t monthsMargin;
    uint8_t coin;
    uint8_t parentCity;
    int16_t parentPhrase;
    int16_t parentItem;
    int16_t parentAmount;
    uint8_t reason[4];
    uint8_t chainMarked;
    uint8_t reserved[13];
} ScenarioEvent;

enum { ScenarioEventCapacity = 150 };

/* The native event object 0x00785D70: the count, then 150 records. */
typedef struct ScenarioEventManager {
    int32_t count;                      /* 0x00785D70 */
    ScenarioEvent events[ScenarioEventCapacity];  /* 0x00785D74 */
} ScenarioEventManager;

/* The whole native event object: the records, then the editor's list state
   and the two BYTE flags its month methods clear. */
typedef struct ScenarioEventObject {
    ScenarioEventManager table;  /* 0x00785D70 */
    int32_t selectedEvent;             /* 0x0078A61C, -1 when constructed */
    int32_t listScroll;                /* 0x0078A620 */
    uint8_t earthquakeDue;             /* 0x0078A624 */
    uint8_t monthFlag;                 /* 0x0078A625, cleared every month */
} ScenarioEventObject;

/* Event 140 holds the invasion data the editor resets on construction. */
enum { ScenarioInvasionDataEvent = 140 };

uint32_t ScenarioValueChoose(ScenarioValue *value,
    uint32_t incomingEax, const RandomGeneratorContext *random);
uint32_t ScenarioEventReset(ScenarioEvent *event,
    const RandomGeneratorContext *random, int16_t civicEntryX,
    int16_t civicEntryY);

_Static_assert(sizeof(ScenarioEvent) == 0x7c,
    "scenario event must keep the native 124-byte record layout");
_Static_assert(offsetof(ScenarioEvent, flags) == 0x28 &&
    offsetof(ScenarioEvent, monthsMargin) == 0x61 &&
    offsetof(ScenarioEvent, reason) == 0x6a,
    "scenario event fields must keep their native offsets");
_Static_assert(offsetof(ScenarioEventObject, table.events) == 4 &&
    offsetof(ScenarioEventObject, selectedEvent) == 0x48ac &&
    offsetof(ScenarioEventObject, listScroll) == 0x48b0 &&
    offsetof(ScenarioEventObject, earthquakeDue) == 0x48b4 &&
    offsetof(ScenarioEventObject, monthFlag) == 0x48b5,
    "scenario event object fields must keep their native offsets");

typedef struct EventQueryContext {
    const ScenarioEvent *events;   /* 0x00785D74 */
    size_t eventCount;                   /* 0x00785D70 */
    const EventReasonPhraseTable *reasonPhrases; /* 0x007854A8 */
} EventQueryContext;

typedef struct EventCalendarView {
    const int16_t *scenarioStartYear;   /* 0x007848D8 */
    const int32_t *currentYear;          /* 0x0078D7BC */
    const int32_t *currentMonth;         /* 0x0078D7C0 */
} EventCalendarView;

typedef struct EventMessagePayload {
    uint16_t callerPhrases[2];
    uint16_t optionalPhrase;
    uint16_t citySlot;
    uint16_t amount;
    uint16_t item;
    uint16_t initialMonths;
    uint16_t remainingMonths;
    uint16_t callerMessageKind;
    uint16_t linkedCitySlot;
    uint16_t unusedPhraseA;
    uint16_t unusedPhraseB;
    uint16_t linkedAmount;
    uint16_t linkedItem;
    uint8_t phraseVariant;
    uint8_t linkedPhraseVariant;
} EventMessagePayload;

_Static_assert(sizeof(EventMessagePayload) == 30 &&
    offsetof(EventMessagePayload, citySlot) == 6 &&
    offsetof(EventMessagePayload, callerMessageKind) == 16 &&
    offsetof(EventMessagePayload, linkedAmount) == 24 &&
    offsetof(EventMessagePayload, linkedPhraseVariant) == 29,
    "native event message payload layout");

uint32_t EventIsFutureResult(
    const ScenarioEvent *event,
    const EventCalendarView *calendar);
uint8_t EventIsRunning(const ScenarioEvent *event,
    const EventCalendarView *calendar);
void EventBuildMessagePayload(const ScenarioEvent *event,
    EventMessagePayload *payload,
    const EmpireCityRecord cities[EmpireCityCount],
    const ScenarioEvent *events, size_t eventCount,
    const EventCalendarView *calendar);

/* Original addresses 0x0044EF60 through 0x0044FD30. */
bool EventParentByFavour(const EventQueryContext *context,
    const ScenarioEvent *event);
/* The reason-group and message-text queries are native thiscall methods
   of the event record (ECX); action selects completed, refused, too late
   or defeat. */
int32_t EventReasonGroup(const ScenarioEvent *event,
    int32_t action);
int32_t EventReasonGroupCompleted(const ScenarioEvent *event);
int32_t EventReasonGroupRefused(const ScenarioEvent *event);
int32_t EventReasonGroupTooLate(const ScenarioEvent *event);
int32_t EventReasonGroupDefeat(const ScenarioEvent *event);
int32_t EventReasonColumn(const ScenarioEvent *event);
int32_t EventMessageTextCompleted(const ScenarioEvent *event);
int32_t EventMessageTextRefused(const ScenarioEvent *event);
int32_t EventMessageTextTooLate(const ScenarioEvent *event);
int32_t EventMessageTextDefeat(const ScenarioEvent *event);
int32_t EventReasonPhrase(const EventQueryContext *context,
    const ScenarioEvent *event, int32_t action);

/* Original addresses 0x00449440 through 0x00449B30. */
/* Complete C translations of 0x00449370, 0x00449380, 0x004493C0 and
 * 0x00449620. */
bool EventTypeUsesCity(const ScenarioEvent *event);
bool EventTypeIsInvasion(const ScenarioEvent *event);
bool EventUsesTradeCity(const ScenarioEvent *event);
bool EventTypeUsesResource(const ScenarioEvent *event);
bool EventTypeResourceEnabled(const ScenarioEvent *event);
int32_t EventTypeResourceMinimum(const ScenarioEvent *event);
int32_t EventTypeResourceMaximum(const ScenarioEvent *event);
uint32_t EventTypeResourceGroup(const ScenarioEvent *event);
bool EventTypeHasAmount(const ScenarioEvent *event);
bool EventRequestResourceAllowed(
    const ScenarioEvent *event, int32_t resource);
int32_t EventResourceList(const ScenarioEvent *event,
    int32_t *resources);
/* 0x00449550 */
bool EventResourceInRange(const ScenarioEvent *event,
    int32_t resource);
bool EventHasMonths(const ScenarioEvent *event);
bool EventGiftResourceAllowed(int32_t resource);
bool EventHasFollowup(const ScenarioEvent *event);
bool EventIsInvasionKind(const ScenarioEvent *event);
bool EventTypeChains(const ScenarioEvent *event);
bool ScenarioEventHasChain(const ScenarioEvent *event);
bool EditorEventHasSubtype(const ScenarioEvent *event);
bool EditorEventHasPhraseNumber(const ScenarioEvent *event);
bool EditorEventHasPhraseList(const ScenarioEvent *event);
int32_t EditorEventSubtypeCount(const ScenarioEvent *event);
void EditorEventSetType(ScenarioEvent *event, int32_t type);
int32_t EventSubtypeGroup(const ScenarioEvent *event);
int32_t EventMonthsRemaining(const ScenarioEvent *event,
    const EventCalendarView *calendar);
int32_t ScenarioValueChoiceCount(
    const ScenarioValue *value);
uint8_t EventRecordIsPendingRequest(const ScenarioEvent *event);
const ScenarioEvent *ScenarioEventById(
    const ScenarioEvent *events, size_t count, int32_t id);
uint32_t EventLinkDistinctResult(
    const ScenarioEvent *events, size_t count,
    const ScenarioEvent *event, int32_t linkedId);
ScenarioEvent *ScenarioRequestNextActive(
    ScenarioEvent *events, int32_t count,
    const ScenarioEvent *previous);
ScenarioEvent *ScenarioInvasionNext(
    ScenarioEvent *events, int32_t count,
    const ScenarioEvent *previous, bool create,
    uint8_t *invasionSearchFlag, int32_t *currentEventIndex);
int32_t ScenarioEventMonthsLeft(
    const ScenarioEvent *event);
bool ScenarioEarthquakeTileFree(const uint32_t *terrain,
    int32_t mapGridStart, int32_t x, int32_t y);
ScenarioEvent *ScenarioInvasionEventAt(
    ScenarioEvent *events, size_t count, int32_t index);
int32_t ScenarioCountEarthquakeEvents(
    const ScenarioEvent *events, size_t count);

/* Complete C translation of Pharaoh.exe 0x0044F660. */
int32_t EventAnnouncementText(const ScenarioEvent *event);
int32_t EventReasonTextVariant(int32_t baseText, int32_t reason);
