/* Invasion event warnings and arrival. */
#include "pharaoh/events/invasion_event.h"

#include <string.h>
#include "pharaoh/scenario/player_record.h"

/* [item - 1] = {phrase, message} for 1, 6, 12, 24 months and other due months. */
static const uint16_t warnings[5][4][2] = {
    {{0xbb, 0x71}, {0xb1, 0x7f}, {0xa7, 0x7c}, {0x104, 0x71}},
    {{0xba, 0x71}, {0xb0, 0x7f}, {0xa6, 0x7c}, {0x103, 0x71}},
    {{0xb9, 0x76}, {0xaf, 0x80}, {0xa5, 0x7d}, {0x102, 0x76}},
    {{0xb8, 0x77}, {0xae, 0x81}, {0xa4, 0x7e}, {0x101, 0x77}},
    {{0xb7, 0x77}, {0xad, 0x81}, {0xa3, 0x7e}, {0x100, 0x77}},
};

void pharaoh_invasion_event_process(const PharaohInvasionEventState *s,
    const PharaohInvasionEventOperations *o, PharaohScenarioEvent *e)
{
    PharaohEventMessagePayload payload;
    const int16_t item = e->item_runtime_value;
    int32_t months, stage, message = 0, kingdom;
    uint8_t bit;

    if ((e->flags & 4u) != 0) {
        return;
    }
    memset(&payload, 0, sizeof payload);
    switch (item) {
    case 1:
        payload.caller_phrases[1] = 0xb6;
        payload.caller_message_kind = 0xbe;
        break;
    case 2:
        payload.caller_phrases[1] = 0xac;
        payload.caller_message_kind = (uint16_t)((o->parent_by_favour(o->user_data, e) != 0) + 0xb4);
        break;
    case 3:
        payload.caller_phrases[1] = 0xa2;
        payload.caller_message_kind = (uint16_t)((o->parent_by_favour(o->user_data, e) != 0) + 0xaa);
        break;
    case 4:
        payload.caller_phrases[1] = 0xff;
        payload.caller_message_kind = 0x107;
        break;
    default:
        break;
    }
    o->build_payload(o->user_data, e, &payload);
    if (o->is_running(o->user_data, e) == 0) {
        return;
    }
    if (o->parent_by_favour(o->user_data, e) != 0
            && (kingdom = ((const PharaohScenarioPlayerRuntime *)(const void *)s->players + *s->current_player)->kingdom_rating,
                kingdom >= 0x0f)) {
        *s->event_popup = 1;
        o->post(o->user_data, 0x78, 0, 0, NULL);
        o->called_off(o->user_data, e);
        return;
    }
    months = o->months_remaining(o->user_data, e);
    if (months == 0) {
        int32_t result = 0;
        uint8_t launched = 0;
        static const int32_t kinds[4] = {-1, 0x0c, 0x0c, 0x0d};
        static const uint16_t phrases[4] = {0xbc, 0xb2, 0xa8, 0x105};
        if (item >= 1 && item <= 4) {
            result = o->launch(o->user_data, item == 1 ? *s->enemy_kind : kinds[item - 1],
                e->amount_runtime_value, e->route_runtime_value, e->attack_target, e->id);
            if (result != 0) {
                *s->event_popup = 1;
                launched = 1;
                if (item == 1) {
                    (void)o->reason_phrase(o->user_data, e, 0);
                }
                payload.caller_phrases[0] = phrases[item - 1];
            }
        }
        e->flags |= 4u;
        if (launched) {
            *s->event_popup = 1;
            o->post(o->user_data, 0x85, *s->invasion_point, result, &payload);
        }
        o->schedule_followup(o->user_data, e, e->on_completed,
            (int16_t)o->reason_phrase(o->user_data, e, 0));
        return;
    }
    switch (months) {
    case 1: stage = 0; bit = 0x10; break;
    case 6: stage = 1; bit = 8; break;
    case 12: stage = 2; bit = 4; break;
    case 24: stage = 3; bit = 2; break;
    default:
        if (o->due(o->user_data, e, 1) == 0 || months <= 1) {
            return;
        }
        stage = 4;
        bit = 1;
        break;
    }
    if (item >= 1 && item <= 4) {
        payload.caller_phrases[0] = warnings[stage][item - 1][0];
        message = warnings[stage][item - 1][1];
    }
    if ((bit & e->invasion_warnings_shown) == 0) {
        e->invasion_warnings_shown |= bit;
        *s->event_popup = o->due(o->user_data, e, 1) != 0;
        o->post(o->user_data, message, 0, 0, &payload);
    }
}
