/* Invasion warning message. */
#include "pharaoh/events/invasion_warning.h"

#include <stddef.h>
#include "pharaoh/ui/message_ids.h"
#include "pharaoh/events/event_queries.h"

void pharaoh_invasion_warning_post(const PharaohInvasionWarningContext *c, int32_t event_id,
    uint32_t argument)
{
    const PharaohScenarioEvent *e;
    PharaohEventMessagePayload payload = {0};

    if (event_id < 0 || (size_t)event_id >= c->query->event_count) {
        return;
    }
    e = &c->query->events[event_id];
    if (e->type != PHARAOH_EVENT_INVASION) {
        return;
    }
    switch (e->item_runtime_value) {
    case 1:
        payload.caller_phrases[1] = 0xb6;
        payload.caller_message_kind = 0xbe;
        break;
    case 2:
        payload.caller_phrases[1] = 0xac;
        payload.caller_message_kind = (uint16_t)(pharaoh_event_parent_by_favour(c->query, e) + 0xb4);
        break;
    case 3:
        payload.caller_phrases[1] = 0xa2;
        payload.caller_message_kind = (uint16_t)(pharaoh_event_parent_by_favour(c->query, e) + 0xaa);
        break;
    case 4:
        payload.caller_phrases[1] = 0xff;
        payload.caller_message_kind = 0x107;
        break;
    default:
        return;
    }
    pharaoh_event_build_message_payload(e, &payload, c->cities, c->query->events,
        c->query->event_count, c->calendar);
    switch (e->item_runtime_value) {
    case 1: payload.caller_phrases[0] = 0x128; break;
    case 2: payload.caller_phrases[0] = 0x127; break;
    case 4: payload.caller_phrases[0] = 0x129; break;
    default: return;
    }
    *c->event_popup = 1;
    pharaoh_city_message_post(c->messages, MessageInvasionWarning, (uint32_t)(int32_t)*c->warning_argument, argument,
        (const int16_t *)(const void *)&payload, 0);
}
