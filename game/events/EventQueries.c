#include "events/EventActions.h"
#include "map/TerrainFlags.h"
#include "events/EventQueries.h"

#include <stdlib.h>

/* The shared generator 0x00D3B364 with its pool 0x00D3B1C8 and index
   0x00D3B1C4: store the 1/7-bit cell, then shift both seeds 31 times. The
   event reset inlines this step once without the full refresh. */
static void EventRandomRememberShift(
    const RandomGeneratorContext *random)
{
    RandomGeneratorValues *const v = random->values;
    int32_t step;
    random->pool[*random->poolIndex] = v->random1_7Bit;
    if (++*random->poolIndex >= 100) *random->poolIndex = 0;
    for (step = 0; step < 31; ++step) {
        const uint32_t feedback1 = ((v->seed1 >> 4) ^ v->seed1) & 1u;
        const uint32_t feedback2 = ((v->seed2 >> 4) ^ v->seed2) & 1u;
        v->seed1 >>= 1;
        v->seed2 >>= 1;
        if (feedback1 != 0u) v->seed1 |= UINT32_C(0x40000000);
        if (feedback2 != 0u) v->seed2 |= UINT32_C(0x40000000);
    }
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x004487F0. */
uint32_t ScenarioValueChoose(ScenarioValue *value,
    uint32_t incomingEax, const RandomGeneratorContext *random)
{
    int32_t fixed = value->fixed;
    int32_t minimum;
    int32_t maximum;
    int32_t divisor;
    uint32_t result = incomingEax;
    if (fixed >= 0) {
        if (value->min < 0) {
            value->value = (int16_t)fixed;
            return result;
        }
    } else {
        minimum = value->min;
        maximum = value->max;
        if (minimum >= 0 && maximum >= 0 && maximum == minimum) {
            value->value = (int16_t)fixed;
            return 1;
        }
    }
    RandomGeneratorAdvance(random);
    fixed = value->fixed;
    if (fixed < 0) {
        minimum = value->min;
        maximum = value->max;
        divisor = maximum - minimum;
        if (divisor == 0) abort();
        result = (uint32_t)((int32_t)random->values->random1_15Bit / divisor);
        value->value = (int16_t)((int32_t)random->values->random1_15Bit % divisor +
            minimum);
        return result;
    }
    minimum = value->min;
    divisor = minimum < 0 ? 1 : (value->max >= 0 ? 3 : 2);
    result = random->values->random1_15Bit / (uint32_t)divisor;
    switch (random->values->random1_15Bit % (uint32_t)divisor) {
        case 0:
            value->value = (int16_t)fixed;
            break;
        case 1:
            value->value = (int16_t)minimum;
            break;
        default:
            result = (uint32_t)(uint16_t)value->max;
            value->value = (int16_t)result;
            break;
    }
    return result;
}

/* Complete five-callee C translation of Pharaoh.exe 0x00448A90. */
uint32_t ScenarioEventReset(ScenarioEvent *event,
    const RandomGeneratorContext *random, int16_t civicEntryX,
    int16_t civicEntryY)
{
    int32_t front;
    event->flags &= ~(uint32_t)EventFlagFired;
    (void)ScenarioValueChoose(&event->item, 0, random);
    (void)ScenarioValueChoose(&event->amount, 0, random);
    (void)ScenarioValueChoose(&event->year, 0, random);
    (void)ScenarioValueChoose(&event->route, 0, random);
    (void)ScenarioValueChoose(&event->invasion, 0, random);
    event->invasionWarningsShown = 0;
    event->state = 0;
    event->monthsLeft = (int16_t)((uint16_t)event->month +
        (uint16_t)event->year.value);
    event->parentId = -1;
    event->parentPhrase = -1;
    event->isActive = 0;
    event->canComplyShown = 0;
    event->parentCity = 0;
    if (event->type == EventEarthquake) {
        for (front = 0; front < 4; ++front) {
            event->data.earthquake.locations[front * 2] = civicEntryX;
            event->data.earthquake.locations[front * 2 + 1] = civicEntryY;
        }
    }
    EventRandomRememberShift(random);
    random->values->random1_7Bit = random->values->seed1 & UINT32_C(0x7f);
    event->monthsMargin = (uint8_t)(
        (random->values->seed1 & UINT32_C(0x7fff)) % 5u + 4u);
    RandomGeneratorAdvance(random);
    event->coin = (uint8_t)(random->values->seed1 & 1u);
    return random->values->random2_3Bit;
}

enum {
    EventInvaderEnemy = 1,
    EventInvaderEgypt = 2,
    EventInvaderPharaoh = 3,
    EventInvaderBedouins = 4,
    EventCityStatusSubtypeCount = 5,
    EventMessageSubtypeCount = 4,
    EventRequestFestivalSubtype = 3,
    EventInvasionPhraseFirstRoute = 9,
    LangGroupCityStatusEvents = 35,
    LangGroupRequestKinds = 149,
    LangGroupMessageEvents = 150
};

/* Native event-type property bytes at 0x005D9C18, 0x005D9C38,
 * 0x005D9C78 and 0x005D9E00. The four accessors below are complete C
 * translations of Pharaoh.exe 0x00449370, 0x00449380, 0x004493C0 and
 * 0x00449620 respectively. Native callers supply an event type in 0..29. */
static const uint8_t eventTypeUsesCity[EventTypeCount] = {
    0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 0, 0, 1, 1,
    0, 0, 1, 1, 1, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0
};

static const uint8_t eventTypeIsInvasion[EventTypeCount] = {
    0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

static const uint8_t eventTypeUsesResource[EventTypeCount] = {
    0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
    1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0
};

/* Native resource editor tables at 0x005D9C58, 0x005D9C98 and
 * 0x005D9D10. These are distinct from the property byte at 0x005D9C78. */
static const uint8_t eventTypeResourceEnabled[EventTypeCount] = {
    0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
    1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0
};

static const int32_t eventTypeResourceMinimum[EventTypeCount] = {
    0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
    1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0
};

static const int32_t eventTypeResourceMaximum[EventTypeCount] = {
    0, 38, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 36, 36,
    36, 36, 0, 0, 0, 0, 0, 0, 38, 0, 0, 0, 0, 0, 0
};

static const uint32_t eventTypeResourceGroup[EventTypeCount] = {
    UINT32_MAX, 23, 34, UINT32_MAX, UINT32_MAX,
    UINT32_MAX, UINT32_MAX, UINT32_MAX, UINT32_MAX, UINT32_MAX,
    UINT32_MAX, UINT32_MAX, UINT32_MAX, 23, 23,
    23, 23, UINT32_MAX, UINT32_MAX, UINT32_MAX,
    UINT32_MAX, UINT32_MAX, UINT32_MAX, 23, UINT32_MAX,
    UINT32_MAX, UINT32_MAX, UINT32_MAX, UINT32_MAX, UINT32_MAX
};

static const uint8_t eventTypeHasAmount[EventTypeCount] = {
    0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0,
    1, 1, 1, 1, 0, 0, 0, 0, 1, 0, 1, 0, 1, 1, 1
};

bool EventTypeUsesCity(const ScenarioEvent *event)
{
    return eventTypeUsesCity[event->type] != 0u;
}

bool EventTypeIsInvasion(const ScenarioEvent *event)
{
    return eventTypeIsInvasion[event->type] != 0u;
}

/* Complete logical-byte translation of Pharaoh.exe 0x00449390. */
bool EventUsesTradeCity(const ScenarioEvent *event)
{
    return EventTypeUsesCity(event) &&
        !EventTypeIsInvasion(event);
}

bool EventTypeUsesResource(const ScenarioEvent *event)
{
    return eventTypeUsesResource[event->type] != 0u;
}

/* Complete C translations of Pharaoh.exe 0x004493B0, 0x004493D0 and
 * 0x004493E0. Native callers supply an event type in 0..29. */
bool EventTypeResourceEnabled(const ScenarioEvent *event)
{
    return eventTypeResourceEnabled[event->type] != 0u;
}

int32_t EventTypeResourceMinimum(const ScenarioEvent *event)
{
    return eventTypeResourceMinimum[event->type];
}

int32_t EventTypeResourceMaximum(const ScenarioEvent *event)
{
    return eventTypeResourceMaximum[event->type];
}

/* Complete C translation of Pharaoh.exe 0x004495C0. */
uint32_t EventTypeResourceGroup(const ScenarioEvent *event)
{
    return eventTypeResourceGroup[event->type];
}

bool EventTypeHasAmount(const ScenarioEvent *event)
{
    return eventTypeHasAmount[event->type] != 0u;
}

static size_t SenderIndex(const ScenarioEvent *event)
{
    return event->senderFaction != 0u ? 1u : 0u;
}

int32_t EventAnnouncementText(const ScenarioEvent *event)
{
    static const int32_t requestText[RequestSubtypeCount] = {
        0x35, 0x11, 0x23, 0x47, 0x59, 0x6b, 0x7d
    };
    static const int32_t invasionText[4] = { 0xbe, 0xb4, 0xaa, 0x107 };

    switch (event->type) {
    case EventRequest:
        if (event->subtype < RequestSubtypeCount)
            return requestText[event->subtype] -
                (event->senderFaction != 0u ? 1 : 0);
        break;
    case EventInvasion:
        if (event->item.value >= 1 && event->item.value <= 4)
            return invasionText[event->item.value - 1];
        break;
    case EventEarthquake: return 0xda;
    case EventSeaTradeProblem: return 0xde;
    case EventLandTradeProblem: return 0xe2;
    case EventWageIncrease: return 0xe6;
    case EventWageDecrease: return 0xea;
    case EventContaminatedWater: return 0xee;
    case EventGoldMineCollapse: return 0xf2;
    case EventDemandIncrease: return 0xd2;
    case EventDemandDecrease: return 0xd6;
    case EventPriceIncrease: return 0xca;
    case EventPriceDecrease: return 0xce;
    case EventReputationIncrease: return 0xc2;
    case EventReputationDecrease: return 0xc6;
    case EventCityStatusChange:
        if (event->subtype < EventCityStatusSubtypeCount)
            return 0x81 + 4 * event->subtype;
        break;
    case EventMessage:
        if (event->subtype < EventMessageSubtypeCount)
            return 0x95 + 4 * event->subtype;
        break;
    case EventFloodWorse: return 0xfa;
    case EventFloodBetter: return 0xfe;
    case EventGiftFromPharaoh:
        return 0x125 - (event->senderFaction != 0u ? 1 : 0);
    default:
        break;
    }
    return -1;
}

/* Complete C translation of Pharaoh.exe 0x0044C0D0. */
const ScenarioEvent *ScenarioEventById(
    const ScenarioEvent *events, size_t count, int32_t id)
{
    /* The native compares the stored count as a signed int32_t. */
    if (id < 0 || id >= (int32_t)count || events == NULL) {
        return NULL;
    }
    return &events[id];
}

/* Complete full-EAX one-callee C translation of Pharaoh.exe 0x004496D0. */
uint32_t EventLinkDistinctResult(
    const ScenarioEvent *events, size_t count,
    const ScenarioEvent *event, int32_t linkedId)
{
    const ScenarioEvent *linked =
        ScenarioEventById(events, count, linkedId);
    if (linked == NULL) return 0;
    if ((linked->flags & EventFlagChainOnly) == 0u)
        return (uint32_t)(uintptr_t)linked & UINT32_C(0xffffff00);
    return ((uint32_t)(int32_t)event->id & UINT32_C(0xffffff00)) |
        (uint32_t)(linkedId != event->id);
}

/* Complete C translation of Pharaoh.exe 0x0044BB90. */
ScenarioEvent *ScenarioInvasionNext(
    ScenarioEvent *events, int32_t count,
    const ScenarioEvent *previous, bool create,
    uint8_t *invasionSearchFlag, int32_t *currentEventIndex)
{
    const int32_t first = previous != NULL ? previous->id + 1 : 0;
    int32_t index = first;

    *invasionSearchFlag = 1;
    while (index < count) {
        ScenarioEvent *event = &events[index];
        if (event->type == EventInvasion) {
            event->id = (int16_t)index;
            *currentEventIndex = index;
            return event;
        }
        ++index;
    }
    if (create && first < 140) {
        events[index].id = (int16_t)index;
        *currentEventIndex = index;
        return &events[140];
    }
    --*currentEventIndex;
    return NULL;
}

/* Complete C translation of Pharaoh.exe 0x0044C100. */
int32_t ScenarioEventMonthsLeft(
    const ScenarioEvent *event)
{
    return event->monthsLeft;
}

/* Complete C translation of Pharaoh.exe 0x0044BD20. */
bool ScenarioEarthquakeTileFree(const uint32_t *terrain,
    int32_t mapGridStart, int32_t x, int32_t y)
{
    return (terrain[mapGridStart + y * 228 + x] & (TerrainFlagRock|TerrainFlagWater|TerrainFlagElevation)) == 0u;
}

/* Complete C translation of Pharaoh.exe 0x0044BB40. The native event store
 * reserves record 140 as a directly addressable invasion slot. */
ScenarioEvent *ScenarioInvasionEventAt(
    ScenarioEvent *events, size_t count, int32_t index)
{
    if (index == 140) return &events[140];
    if (index < 0 || (size_t)index >= count) return NULL;
    return events[index].type == EventInvasion ? &events[index] : NULL;
}

/* Complete C translation of Pharaoh.exe 0x0044BD00. */
int32_t ScenarioCountEarthquakeEvents(
    const ScenarioEvent *events, size_t count)
{
    size_t index;
    int32_t result = 0;
    for (index = 0; index < count; ++index)
        if (events[index].type == EventEarthquake) ++result;
    return result;
}

static const ScenarioEvent *EventById(
    const EventQueryContext *context, int32_t id)
{
    return ScenarioEventById(
        context->events, context->eventCount, id);
}

bool EventParentByFavour(const EventQueryContext *context,
    const ScenarioEvent *event)
{
    const ScenarioEvent *parent = EventById(context, event->parentId);
    return parent != NULL && (parent->flags & EventFlagByFavour) != 0u;
}

/* Complete C translation of Pharaoh.exe 0x0044F120. */
int32_t EventReasonGroup(const ScenarioEvent *event,
    int32_t action)
{
    switch ((uint32_t)action) {
        case EventOutcomeCompleted: return EventReasonGroupCompleted(event);
        case EventOutcomeRefused: return EventReasonGroupRefused(event);
        case EventOutcomeTooLate: return EventReasonGroupTooLate(event);
        case EventOutcomeDefeat: return EventReasonGroupDefeat(event);
        default: return -1;
    }
}

/* The request subtype (record +0x60) selects one entry of a native table;
   out-of-range subtypes return -1. */
static int32_t RequestSubtypeValue(const ScenarioEvent *event,
    const int32_t values[7])
{
    return event->subtype < 7u ? values[event->subtype] : -1;
}

/* The invasion queries switch on the item word at record +0x04. */
static int32_t InvaderValue(const ScenarioEvent *event,
    const int32_t values[4])
{
    const uint16_t invader = (uint16_t)event->item.value;
    return invader >= 1u && invader <= 4u ? values[invader - 1u] : -1;
}

/* Shared shape of 0x0044F170 and 0x0044F470: request, invasion, city
   status and message subtypes come from tables, every other type from a
   fixed value (-1 when absent). */
typedef struct EventReasonValues {
    int32_t request[7];
    int32_t invasion[4];
    int32_t byType[EventTypeCount];
    int32_t cityStatus[5];
    int32_t message[4];
} EventReasonValues;

static int32_t EventReasonValue(const ScenarioEvent *event,
    const EventReasonValues *values)
{
    switch (event->type) {
        case EventRequest:
            return RequestSubtypeValue(event, values->request);
        case EventInvasion:
            return InvaderValue(event, values->invasion);
        case EventCityStatusChange:
            return event->subtype < 5u ? values->cityStatus[event->subtype] : -1;
        case EventMessage:
            return event->subtype < 4u ? values->message[event->subtype] : -1;
        default:
            return event->type < EventTypeCount ?
                values->byType[event->type] : -1;
    }
}

/* Complete C translation of Pharaoh.exe 0x0044F170. */
int32_t EventReasonGroupCompleted(const ScenarioEvent *event)
{
    static const EventReasonValues values = {
        { 8, 0, 4, 0x0b, 0x0e, 0x11, 0x14 },
        { 0x20, 0x21, 0x22, 0x32 },
        { -1, -1, -1, 0x2b, -1, -1, 0x2c, 0x2d, 0x29, 0x2a, 0x2e, 0x2f, 0x2f,
          0x25, 0x26, 0x27, 0x28, 0x23, 0x24, -1, -1, 0x30, 0x31, 0x35,
          -1, -1, -1, -1, -1, -1 },
        { 0x17, 0x18, 0x19, 0x1a, 0x1b },
        { 0x1c, 0x1d, 0x1e, 0x1f }
    };
    return EventReasonValue(event, &values);
}

/* Complete C translation of Pharaoh.exe 0x0044F360. */
int32_t EventReasonGroupRefused(const ScenarioEvent *event)
{
    static const int32_t request[7] = { 10, 3, 7, 0x0d, 0x10, 0x13, 0x16 };
    if (event->type == EventRequest) {
        return RequestSubtypeValue(event, request);
    }
    return event->type == EventGiftFromPharaoh ? 0x33 : -1;
}

/* Complete C translation of Pharaoh.exe 0x0044F3D0. */
int32_t EventReasonGroupTooLate(const ScenarioEvent *event)
{
    static const int32_t request[7] = { 9, 2, 6, 0x0c, 0x0f, 0x12, 0x15 };
    if (event->type == EventRequest) {
        return RequestSubtypeValue(event, request);
    }
    return event->type == EventGiftFromPharaoh ? 0x34 : -1;
}

/* Complete C translation of Pharaoh.exe 0x0044F440. */
int32_t EventReasonGroupDefeat(const ScenarioEvent *event)
{
    if (event->type != EventRequest) return -1;
    if (event->subtype == 1u) return 1;
    if (event->subtype == 2u) return 5;
    return -1;
}

/* Complete C translation of Pharaoh.exe 0x0044F470. */
int32_t EventReasonColumn(const ScenarioEvent *event)
{
    static const EventReasonValues values = {
        { 2, 0, 1, 3, 4, 5, 6 },
        { 0x10, 0x11, 0x12, 0x22 },
        { -1, -1, -1, 0x1b, -1, -1, 0x1c, 0x1d, 0x19, 0x1a, 0x1e, 0x1f, 0x1f,
          0x15, 0x16, 0x17, 0x18, 0x13, 0x14, -1, -1, 0x20, 0x21, 0x23,
          -1, -1, -1, -1, -1, -1 },
        { 7, 8, 9, 10, 0x0b },
        { 0x0c, 0x0d, 0x0e, 0x0f }
    };
    return EventReasonValue(event, &values);
}

/* Request message text, by the sender byte at record +0x56 and the
   request subtype. */
static int32_t RequestMessageText(const ScenarioEvent *event,
    const int32_t own[7], const int32_t sent[7])
{
    return RequestSubtypeValue(event,
        event->senderFaction != 0u ? sent : own);
}

/* Complete C translation of Pharaoh.exe 0x0044F8C0. */
int32_t EventMessageTextCompleted(const ScenarioEvent *event)
{
    static const int32_t own[7] = { 0x2f, 9, 0x1b, 0x41, 0x53, 0x65, 0x77 };
    static const int32_t sent[7] = { 0x2e, 8, 0x1a, 0x40, 0x52, 100, 0x76 };
    static const EventReasonValues values = {
        { 0 },
        { 0xbd, 0xb3, 0xa9, 0x106 },
        { -1, -1, -1, 0xd9, -1, -1, 0xdd, 0xe1, 0xe5, 0xe9, 0xed, 0xf1, -1,
          0xd1, 0xd5, 0xc9, 0xcd, 0xc1, 0xc5, -1, -1, 0xf9, 0xfd, -1,
          -1, -1, -1, -1, -1, -1 },
        { 0x80, 0x84, 0x88, 0x8c, 0x90 },
        { 0x94, 0x98, 0x9c, 0xa0 }
    };
    if (event->type == EventRequest) {
        return RequestMessageText(event, own, sent);
    }
    if (event->type == EventGiftFromPharaoh) {
        return 0x11f - (event->senderFaction != 0u ? 1 : 0);
    }
    return EventReasonValue(event, &values);
}

/* Complete C translation of Pharaoh.exe 0x0044FB20. */
int32_t EventMessageTextRefused(const ScenarioEvent *event)
{
    static const int32_t own[7] = { 0x33, 0x0d, 0x1f, 0x45, 0x57, 0x69, 0x7b };
    static const int32_t sent[7] = { 0x32, 0x0c, 0x1e, 0x44, 0x56, 0x68, 0x7a };
    if (event->type == EventRequest) {
        return RequestMessageText(event, own, sent);
    }
    if (event->type == EventGiftFromPharaoh) {
        return 0x123 - (event->senderFaction != 0u ? 1 : 0);
    }
    return -1;
}

/* Complete C translation of Pharaoh.exe 0x0044FC00. */
int32_t EventMessageTextTooLate(const ScenarioEvent *event)
{
    static const int32_t own[7] = { 0x31, 0x0b, 0x1d, 0x43, 0x55, 0x67, 0x79 };
    static const int32_t sent[7] = { 0x30, 10, 0x1c, 0x42, 0x54, 0x66, 0x78 };
    if (event->type == EventRequest) {
        return RequestMessageText(event, own, sent);
    }
    if (event->type == EventGiftFromPharaoh) {
        return 0x121 - (event->senderFaction != 0u ? 1 : 0);
    }
    return -1;
}

/* Complete C translation of Pharaoh.exe 0x0044FCE0. */
int32_t EventMessageTextDefeat(const ScenarioEvent *event)
{
    if (event->type != EventRequest) return -1;
    if (event->subtype == 1u) return event->senderFaction != 0u ? 0x0e : 0x0f;
    if (event->subtype == 2u) return event->senderFaction != 0u ? 0x20 : 0x21;
    return -1;
}

/* Complete C translation of Pharaoh.exe 0x0044FD30 (thiscall on the event).
   A reason byte of 6 or more takes the phrase from the 54x36 reason table
   0x007854A8 by this event's group and the linked event's column. */
int32_t EventReasonPhrase(const EventQueryContext *context,
    const ScenarioEvent *event, int32_t action)
{
    int32_t id;
    uint32_t variant;
    const ScenarioEvent *next;

    switch ((uint32_t)action) {
        case EventOutcomeCompleted: id = event->onCompleted; variant = event->reason[0]; break;
        case EventOutcomeRefused: id = event->onRefusal; variant = event->reason[1]; break;
        case EventOutcomeTooLate: id = event->onTooLate; variant = event->reason[2]; break;
        case EventOutcomeDefeat: id = event->onDefeat; variant = event->reason[3]; break;
        default: return -1;
    }
    next = EventById(context, id);
    if (variant >= 6u) {
        int32_t group;
        int32_t column;
        if (next == NULL) return -1;
        group = EventReasonGroup(event, action);
        column = EventReasonColumn(next);
        if (group < 0 || group >= EventReasonGroupCount ||
            column < 0 || column >= EventReasonColumnCount) {
            variant = 0u;
        } else {
            variant = context->reasonPhrases->value[group][column];
        }
    }
    if (variant >= 3u && variant <= 5u && next != NULL) {
        return EventReasonTextVariant(
            EventAnnouncementText(next), (int32_t)variant);
    }
    if (variant >= 6u) return -1;
    switch (action) {
        case EventOutcomeCompleted:
            return EventReasonTextVariant(
                EventMessageTextCompleted(event), (int32_t)variant);
        case EventOutcomeRefused:
            return EventReasonTextVariant(
                EventMessageTextRefused(event), (int32_t)variant);
        case EventOutcomeTooLate:
            return EventReasonTextVariant(
                EventMessageTextTooLate(event), (int32_t)variant);
        default:
            return EventReasonTextVariant(
                EventMessageTextDefeat(event), (int32_t)variant);
    }
}

static bool IsFestivalSupply(int32_t resource)
{
    if (resource >= ResourceMinFood &&
        resource < ResourceMaxFood) {
        return true;
    }
    return resource == Beer || resource == Linen ||
        resource == LuxuryGoods ||
        resource == Deben;
}

static bool IsBuildingMaterial(int32_t resource)
{
    return resource == Bricks ||
        resource == Wood || resource == PlainStone ||
        resource == Limestone ||
        resource == Granite ||
        resource == Sandstone || resource == Deben;
}

/* Complete C translation of Pharaoh.exe 0x00449440. */
bool EventRequestResourceAllowed(
    const ScenarioEvent *event, int32_t resource)
{
    switch (event->subtype) {
        case RequestGeneric:
        case RequestCityInTrouble:
            return resource != Troops &&
                resource != Gold && resource != UnusedResource;
        case RequestTroops:
        case 2:
            return resource == Troops;
        case RequestFestival:
            return IsFestivalSupply(resource);
        case RequestConstruction:
            return IsBuildingMaterial(resource);
        case RequestFamine:
            return resource >= ResourceMinFood &&
                resource < ResourceMaxFood;
        default:
            return false;
    }
}

/* Complete C translation of Pharaoh.exe 0x00449550. */
bool EventResourceInRange(const ScenarioEvent *event,
    int32_t resource)
{
    if (resource < EventTypeResourceMinimum(event) ||
        resource >= EventTypeResourceMaximum(event)) {
        return false;
    }
    switch (event->type) {
        case EventRequest:
            return EventRequestResourceAllowed(event, resource);
        case EventGiftFromPharaoh:
            return EventGiftResourceAllowed(resource);
        case EventDemandIncrease:
        case EventDemandDecrease:
        case EventPriceIncrease:
        case EventPriceDecrease:
            return resource != UnusedResource &&
                resource != Gold;
        default:
            return true;
    }
}

/* Complete C translation of Pharaoh.exe 0x004493F0. */
int32_t EventResourceList(const ScenarioEvent *event,
    int32_t *resources)
{
    int32_t count = 0;
    for (int32_t resource = EventTypeResourceMinimum(event);
         resource < EventTypeResourceMaximum(event); ++resource) {
        if (EventResourceInRange(event, resource)) {
            resources[count++] = resource;
        }
    }
    return count;
}

/* Complete C translation of Pharaoh.exe 0x004495D0. */
bool EventHasMonths(const ScenarioEvent *event)
{
    return event->type == EventRequest || event->type == EventInvasion;
}

/* Complete C translation of Pharaoh.exe 0x00449530. */
bool EventGiftResourceAllowed(int32_t resource)
{
    return resource != Troops &&
        resource != UnusedResource;
}

/* Complete C translation of Pharaoh.exe 0x00449600. */
bool EventHasFollowup(const ScenarioEvent *event)
{
    return event->type == EventRequest && event->subtype != 0u &&
        event->subtype <= 2u;
}

/* Complete C translation of Pharaoh.exe 0x00449630. */
bool EventIsInvasionKind(const ScenarioEvent *event)
{
    return event->type == EventInvasion;
}

/* Complete C translation of Pharaoh.exe 0x00449640. */
bool EditorEventHasSubtype(const ScenarioEvent *event)
{
    return event->type == EventRequest ||
        event->type == EventCityStatusChange ||
        event->type == EventMessage;
}

/* Complete logical-byte translation of Pharaoh.exe 0x00449660. */
bool EditorEventHasPhraseNumber(const ScenarioEvent *event)
{
    int16_t route;
    if (event->type != EventInvasion) {
        return false;
    }
    if (event->route.fixed < 0) {
        route = event->route.max;
    } else if (event->route.min < 0) {
        route = event->route.fixed;
    } else {
        return false;
    }
    return route >= EventInvasionPhraseFirstRoute;
}

/* Complete C translation of Pharaoh.exe 0x00449690. */
bool EditorEventHasPhraseList(const ScenarioEvent *event)
{
    return event->type == EventRequest &&
        event->subtype == EventRequestFestivalSubtype;
}

/* Complete C translation of Pharaoh.exe 0x00449B00. */
int32_t EditorEventSubtypeCount(const ScenarioEvent *event)
{
    switch (event->type) {
        case EventRequest:
            return RequestSubtypeCount;
        case EventCityStatusChange:
            return EventCityStatusSubtypeCount;
        case EventMessage:
            return EventMessageSubtypeCount;
        default:
            return 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x00449710. */
void EditorEventSetType(ScenarioEvent *event, int32_t type)
{
    const uint8_t next = (uint8_t)type;
    if (event->type == next) {
        return;
    }
    event->type = next;
    event->item.fixed = 1;
    event->item.min = -1;
    event->item.max = -1;
    if ((event->flags & EventFlagByFavour) != 0u &&
        next != EventInvasion) {
        event->flags = 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x004496B0. */
bool EventTypeChains(const ScenarioEvent *event)
{
    return event->type == EventRequest ||
        event->type == EventGiftFromPharaoh;
}

/* Complete C translation of Pharaoh.exe 0x004495F0. The native entry ignores
 * its ECX receiver and writes only the logical true result. */
bool ScenarioEventHasChain(const ScenarioEvent *event)
{
    (void)event;
    return true;
}

/* Complete C translation of Pharaoh.exe 0x00449B30. */
int32_t EventSubtypeGroup(const ScenarioEvent *event)
{
    switch (event->type) {
        case EventRequest:
            return LangGroupRequestKinds;
        case EventCityStatusChange:
            return LangGroupCityStatusEvents;
        case EventMessage:
            return LangGroupMessageEvents;
        default:
            return -1;
    }
}

/* Complete C translation of Pharaoh.exe 0x0044D750. Unsigned intermediates
 * preserve native 32-bit wraparound. */
int32_t EventMonthsRemaining(const ScenarioEvent *event,
    const EventCalendarView *calendar)
{
    const uint32_t eventYear = (uint32_t)(int32_t)event->year.value;
    const uint32_t startYear = (uint32_t)(int32_t)*calendar->scenarioStartYear;
    const uint32_t currentYear = (uint32_t)*calendar->currentYear;
    const uint32_t initialMonths = (uint32_t)(int32_t)event->monthsInitial;
    const uint32_t eventMonth = event->month;
    const uint32_t currentMonth = (uint32_t)*calendar->currentMonth;
    return (int32_t)(initialMonths +
        (eventYear + startYear - currentYear) * 12u +
        eventMonth - currentMonth);
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x0044D6D0. */
uint32_t EventIsFutureResult(
    const ScenarioEvent *event,
    const EventCalendarView *calendar)
{
    const uint32_t eventYear =
        (uint32_t)(int32_t)event->year.value +
        (uint32_t)(int32_t)*calendar->scenarioStartYear;
    const int32_t currentYear = *calendar->currentYear;

    if (currentYear < (int32_t)eventYear) {
        return (eventYear & UINT32_C(0xFFFFFF00)) | UINT32_C(1);
    }
    if (currentYear > (int32_t)eventYear) {
        return eventYear & UINT32_C(0xFFFFFF00);
    }
    return (uint32_t)(*calendar->currentMonth < (int32_t)event->month);
}

/* Complete logical-byte one-callee translation of Pharaoh.exe 0x0044D700.
 * Native consumers test AL; upper EAX bits are inherited register state. */
uint8_t EventIsRunning(const ScenarioEvent *event,
    const EventCalendarView *calendar)
{
    uint32_t elapsed;
    if ((event->flags & (EventFlagChainOnly | EventFlagByFavour)) != 0u) return 0;
    if ((uint8_t)EventIsFutureResult(event, calendar) != 0u)
        return 0;
    elapsed = (uint32_t)*calendar->currentYear -
        (uint32_t)(int32_t)event->year.value -
        (uint32_t)(int32_t)*calendar->scenarioStartYear;
    elapsed = elapsed * 12u - (uint32_t)event->month +
        (uint32_t)*calendar->currentMonth;
    return (uint8_t)((int32_t)elapsed <= (int32_t)event->monthsInitial);
}

/* Complete four-callee C translation of Pharaoh.exe 0x0044E6F0. */
void EventBuildMessagePayload(const ScenarioEvent *event,
    EventMessagePayload *payload,
    const EmpireCityRecord cities[EmpireCityCount],
    const ScenarioEvent *events, size_t eventCount,
    const EventCalendarView *calendar)
{
    uint16_t citySlot = (uint16_t)EmpireCityForTradeRoute(
        cities, (uint32_t)(int32_t)event->route.value);
    payload->citySlot = citySlot;
    payload->linkedCitySlot = citySlot;
    payload->linkedAmount = (uint16_t)event->amount.value;
    payload->linkedItem = (uint16_t)event->item.value;
    payload->linkedPhraseVariant = event->phraseVariant;
    if (ScenarioEventById(
        events, eventCount, event->parentId) != NULL) {
        int16_t parentPhrase = event->parentPhrase;
        if (parentPhrase >= 0)
            payload->callerMessageKind = (uint16_t)parentPhrase;
        if (event->parentCity != 0u) {
            payload->linkedCitySlot =
                (uint16_t)EmpireCityForTradeRoute(
                    cities, (uint32_t)event->parentCity);
        }
        payload->linkedAmount = (uint16_t)event->parentAmount;
        payload->linkedItem = (uint16_t)event->parentItem;
        payload->linkedPhraseVariant = event->parentPhraseVariant;
    }
    payload->optionalPhrase = UINT16_MAX;
    payload->amount = (uint16_t)event->amount.value;
    payload->item = (uint16_t)event->item.value;
    payload->initialMonths = (uint16_t)event->monthsInitial;
    payload->remainingMonths =
        (uint16_t)EventMonthsRemaining(event, calendar);
    payload->unusedPhraseA = 0;
    citySlot = event->phraseVariant;
    payload->unusedPhraseB = 0;
    payload->phraseVariant = (uint8_t)citySlot;
}

/* Complete C translation of Pharaoh.exe 0x0044C960. */
int32_t ScenarioValueChoiceCount(
    const ScenarioValue *value)
{
    if (value->fixed >= 0) {
        if (value->min < 0) return 1;
        return (value->max >= 0) + 2;
    }
    if (value->min >= 0 && value->max >= 0)
        return (int32_t)value->max - (int32_t)value->min + 1;
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x0044FEC0. These are the 126
 * switch keys in native order; alternatives occupy IDs 298..549. */
int32_t EventReasonTextVariant(int32_t baseText, int32_t reason)
{
    static const uint16_t baseTexts[126] = {
        8,9,10,11,12,13,14,15,16,17,26,27,28,29,30,31,32,33,34,35,
        46,47,48,49,50,51,52,53,64,65,66,67,68,69,70,71,
        82,83,84,85,86,87,88,89,100,101,102,103,104,105,106,107,
        118,119,120,121,122,123,124,125,128,129,132,133,136,137,
        140,141,144,145,148,149,152,153,156,157,160,161,
        169,170,179,180,189,190,193,194,197,198,201,202,205,206,
        209,210,213,214,217,218,221,222,225,226,229,230,233,234,
        237,238,241,242,245,246,249,250,253,254,262,263,
        286,287,288,289,290,291,292,293
    };
    int32_t variant = reason % 3;
    size_t first = 0;
    size_t end = 126;
    if (variant < 0) return -1;
    while (first < end) {
        const size_t middle = first + (end - first) / 2;
        if (baseText < baseTexts[middle]) end = middle;
        else if (baseText > baseTexts[middle]) first = middle + 1;
        else return variant == 0 ? baseText :
            298 + 2 * (int32_t)middle + variant - 1;
    }
    return -1;
}
/* Complete C translation of Pharaoh.exe 0x0044C780. */
void ScenarioValuePackRange(ScenarioValue *value,
    int16_t fixed, int16_t minimum, int16_t maximum)
{
    if (fixed < 0) {
        if (minimum >= 0) {
            fixed = minimum;
            minimum = -1;
        } else if (maximum >= 0) {
            fixed = maximum;
            maximum = -1;
        }
    }
    if (minimum < 0 && maximum >= 0) {
        minimum = maximum;
        maximum = -1;
    }
    value->fixed = fixed;
    value->min = minimum;
    value->max = maximum;
}

