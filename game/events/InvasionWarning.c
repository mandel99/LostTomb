/* Invasion warning message. */
#include "events/InvasionWarning.h"

#include <stddef.h>
#include "ui/MessageIds.h"
#include "events/EventQueries.h"

void InvasionWarningPost(const InvasionWarningContext *c, int32_t eventId,
    uint32_t argument)
{
    const ScenarioEvent *e;
    EventMessagePayload payload = {0};

    if (eventId < 0 || (size_t)eventId >= c->query->eventCount) {
        return;
    }
    e = &c->query->events[eventId];
    if (e->type != EventInvasion) {
        return;
    }
    switch (e->itemRuntimeValue) {
    case 1:
        payload.callerPhrases[1] = 0xb6;
        payload.callerMessageKind = 0xbe;
        break;
    case 2:
        payload.callerPhrases[1] = 0xac;
        payload.callerMessageKind = (uint16_t)(EventParentByFavour(c->query, e) + 0xb4);
        break;
    case 3:
        payload.callerPhrases[1] = 0xa2;
        payload.callerMessageKind = (uint16_t)(EventParentByFavour(c->query, e) + 0xaa);
        break;
    case 4:
        payload.callerPhrases[1] = 0xff;
        payload.callerMessageKind = 0x107;
        break;
    default:
        return;
    }
    EventBuildMessagePayload(e, &payload, c->cities, c->query->events,
        c->query->eventCount, c->calendar);
    switch (e->itemRuntimeValue) {
    case 1: payload.callerPhrases[0] = 0x128; break;
    case 2: payload.callerPhrases[0] = 0x127; break;
    case 4: payload.callerPhrases[0] = 0x129; break;
    default: return;
    }
    *c->eventPopup = 1;
    CityMessagePost(c->messages, MessageInvasionWarning, (uint32_t)(int32_t)*c->warningArgument, argument,
        (const int16_t *)(const void *)&payload, 0);
}
