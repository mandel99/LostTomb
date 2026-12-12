/* Gift scenario events. */
#include "pharaoh/events/gift_event.h"
#include "pharaoh/scenario/player_record.h"

#include <stddef.h>
#include <string.h>

/* Room for the gift: text base 0x111/0x115 (none), 0x10F/0x113 (some) with
   phrase B 0 or 7, or 0x10D (money) / 0x10B with phrase B 5. */
static void room_phrase(const PharaohScenarioEvent *e, PharaohEventMessagePayload *p,
    int32_t room, int32_t amount, int32_t none, int32_t some)
{
    const uint16_t faction = e->sender_faction != 0;

    if (room < amount) {
        if (room < amount / 2) {
            p->unused_phrase_b = 0;
            p->caller_phrases[0] = (uint16_t)(none - faction);
        } else {
            p->unused_phrase_b = 7;
            p->caller_phrases[0] = (uint16_t)(some - faction);
        }
    } else {
        p->unused_phrase_b = 5;
        p->caller_phrases[0] = (uint16_t)((e->item_runtime_value == 0x24 ? 0x10d : 0x10b) - faction);
    }
}

static int32_t room_for(const PharaohGiftEventState *s, const PharaohGiftEventOperations *o,
    const PharaohScenarioEvent *e)
{
    if (e->item_runtime_value == 0x24) {
        return e->amount_runtime_value;
    }
    return o->store_capacity(o->user_data, *s->current_player, e->item_runtime_value) / 100;
}

void pharaoh_gift_event_process(const PharaohGiftEventState *s,
    const PharaohGiftEventOperations *o, PharaohScenarioEvent *e)
{
    PharaohEventMessagePayload payload;
    const uint16_t faction = e->sender_faction != 0;
    int32_t linked, reason;

    if (e->state == GiftStateFinished) {
        return;
    }
    memset(&payload, 0, sizeof payload);
    payload.caller_phrases[1] = e->sender_faction == 0 ? 0x109 : 0x108;
    payload.caller_message_kind = (uint16_t)o->announcement_text(o->user_data, e);
    o->build_payload(o->user_data, e, &payload);
    if (e->state != GiftStateAccepted && e->state != GiftStateRefused &&
        e->state != GiftStateTooLate) {
        const int32_t amount = e->amount_runtime_value;
        int32_t room;
        if (e->is_active == 0) {
            if ((e->flags & 0x11u) != 0 || *s->year != e->year_runtime_value + *s->start_year
                    || *s->month != e->month) {
                return;
            }
            e->is_active = 1;
            room = room_for(s, o, e);
            if (room < amount && room < amount / 2) {
                e->months_left = 1;
            }
            room_phrase(e, &payload, room, amount, 0x111, 0x10f);
            *s->event_popup = 1;
            o->post(o->user_data, 0x84, e->id, &payload);
            e->state = (int16_t)(2 - (payload.unused_phrase_b != 0));
            return;
        }
        if (--e->months_left > 0) {
            return;
        }
        room = room_for(s, o, e);
        if (e->state == 2) {
            room_phrase(e, &payload, room, amount, 0x111, 0x10f);
            *s->event_popup = 1;
            o->post(o->user_data, 0x84, e->id, &payload);
            e->state = (int16_t)(4 - (payload.unused_phrase_b != 0));
        } else if (e->state == 4) {
            room_phrase(e, &payload, room, amount, 0x115, 0x113);
            *s->event_popup = 1;
            o->post(o->user_data, 0x84, e->id, &payload);
            e->state = payload.unused_phrase_b != 0 ? 5 : GiftStateTooLate;
        }
        return;
    }
    *s->event_popup = 1;
    if (e->state == GiftStateAccepted) {
        payload.unused_phrase_a = (uint16_t)e->amount_runtime_value;
        if (e->item_runtime_value == 0x24) {
            PharaohScenarioPlayerRuntime *p =
                (PharaohScenarioPlayerRuntime *)(void *)s->players + *s->current_player;
            p->treasury = (int32_t)((uint32_t)p->treasury + (uint32_t)e->amount_runtime_value);
            p->carried_income_current_year += (uint32_t)e->amount_runtime_value;
            payload.caller_phrases[0] = (uint16_t)(0x119 - faction);
        } else {
            const int16_t stored = (int16_t)o->store_anywhere(o->user_data, e->item_runtime_value,
                e->amount_runtime_value * 100, 0);
            payload.caller_phrases[0] = (uint16_t)(0x117 - faction);
            payload.unused_phrase_a = (uint16_t)(int16_t)(stored / 100);
        }
        linked = e->on_completed;
        reason = 0;
    } else if (e->state == GiftStateRefused) {
        payload.caller_phrases[0] = (uint16_t)(0x11d - faction);
        linked = e->on_refusal;
        reason = 1;
    } else {
        payload.caller_phrases[0] = (uint16_t)(0x115 - faction);
        linked = e->on_too_late;
        reason = 2;
    }
    o->post(o->user_data, 0x84, e->id, &payload);
    if (o->link_distinct(o->user_data, e, linked) != 0) {
        o->schedule_followup(o->user_data, e, linked, (int16_t)o->reason_phrase(o->user_data, e, reason));
    }
    e->state = GiftStateFinished;
    e->is_active = 0;
    e->flags |= 4u;
}
