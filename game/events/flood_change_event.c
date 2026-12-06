/* Scenario flood quality change event. */
#include "pharaoh/events/flood_change_event.h"
#include "pharaoh/ui/message_ids.h"

void FloodManagerOverrideNextFloodQuality(const PharaohFloodChangeState *s,
    const PharaohFloodChangeOperations *o, PharaohScenarioEvent *event, int32_t increase)
{
    PharaohEventMessagePayload payload = {0};
    int32_t message;

    if (*s->editor_active == 1 || o->due(o->user_data, 0) == 0) {
        return;
    }
    event->flags |= 4u;
    if (increase == 0) {
        o->reduce_flood(o->user_data);
        payload.caller_phrases[1] = 0xf7;
        payload.caller_phrases[0] = 0xf8;
        payload.caller_message_kind = (uint16_t)o->announcement_text(o->user_data, event);
        message = MessageNilometerPredictionNoInundation;
    } else {
        o->increase_flood(o->user_data);
        payload.caller_phrases[1] = 0xfb;
        payload.caller_phrases[0] = 0xfc;
        payload.caller_message_kind = (uint16_t)o->announcement_text(o->user_data, event);
        message = MessageNilometerPredictionPerfect;
    }
    o->build_payload(o->user_data, event, &payload);
    *s->event_popup = 1;
    o->post(o->user_data, message, &payload);
    if (o->link_distinct(o->user_data, event, event->on_completed) != 0) {
        o->schedule_followup(o->user_data, event, event->on_completed,
            (int16_t)o->reason_phrase(o->user_data, event, 0));
    }
}
