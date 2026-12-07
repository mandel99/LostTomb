#include "pharaoh/events/gift_buttons.h"

#include <stddef.h>

enum {
    GIFT_DIALOG_REFUSE = 1,
    GIFT_DIALOG_LATER = 2,
    GIFT_DIALOG_ACCEPT = 4,
    GIFT_STATE_OFFERED = 1,
    GIFT_STATE_OFFER_AGAIN = 2,
    GIFT_STATE_OFFERED_AGAIN = 3,
    GIFT_STATE_OFFER_LAST = 4,
    GIFT_STATE_ACCEPTED = 6,
    GIFT_STATE_REFUSED = 7,
    GIFT_STATE_TOO_LATE = 8,
    MESSAGE_RECORD_SIZE = 0x30,
    PLAYER_RECORD_SIZE = 0x49d8,
    PLAYER_GIFT_RECEIVED = 0x49a4 /* 0x00EA6214 - 0x00EA1870 */
};

_Static_assert(sizeof(PharaohScenarioEventManager) == 0x48ac,
    "native event object 0x00785D70");

/* Complete C translation of Pharaoh.exe 0x0044EDD0. */
PharaohScenarioEvent *pharaoh_gift_for_message(
    PharaohScenarioEventManager *manager,
    const PharaohEventMessagePayload *payload)
{
    for (int32_t index = 0; index < manager->count; ++index) {
        PharaohScenarioEvent *event = &manager->events[index];
        if (event->type == PHARAOH_EVENT_GIFT_FROM_PHARAOH &&
            event->is_active != 0u &&
            (int16_t)payload->amount == event->amount.value &&
            (int16_t)payload->item == event->item.value) {
            event->id = (int16_t)index;
            return event;
        }
    }
    return NULL;
}

/* The shown message's payload with its unused_phrase_b word cleared. */
static PharaohScenarioEvent *shown_gift(const PharaohGiftButtonContext *c)
{
    PharaohEventMessagePayload *payload = (PharaohEventMessagePayload *)(void *)
        (c->message_payloads + MESSAGE_RECORD_SIZE * *c->shown_message);
    payload->unused_phrase_b = 0;
    return pharaoh_gift_for_message(c->manager, payload);
}

/* Complete C translation of Pharaoh.exe 0x0044EE30. */
void pharaoh_gift_accept(const PharaohGiftButtonContext *c)
{
    PharaohScenarioEvent *event;
    if ((*c->dialog_flags & GIFT_DIALOG_ACCEPT) == 0u) return;
    event = shown_gift(c);
    if (event == NULL) return;
    event->state = GIFT_STATE_ACCEPTED;
    c->process(c->user_data, event);
    c->close_dialog(c->user_data);
    c->players[(size_t)*c->current_player * PLAYER_RECORD_SIZE +
        PLAYER_GIFT_RECEIVED + event->item.value] = 1;
    c->determine_resources(c->user_data);
}

/* Complete C translation of Pharaoh.exe 0x0044EEA0. */
void pharaoh_gift_refuse(const PharaohGiftButtonContext *c)
{
    PharaohScenarioEvent *event;
    if ((*c->dialog_flags & GIFT_DIALOG_REFUSE) == 0u) return;
    event = shown_gift(c);
    if (event == NULL) return;
    event->state = GIFT_STATE_REFUSED;
    c->process(c->user_data, event);
    c->close_dialog(c->user_data);
}

/* Complete C translation of Pharaoh.exe 0x0044EEF0. */
void pharaoh_gift_later(const PharaohGiftButtonContext *c)
{
    PharaohScenarioEvent *event;
    if ((*c->dialog_flags & GIFT_DIALOG_LATER) == 0u) return;
    event = shown_gift(c);
    if (event == NULL) return;
    if (event->state == GIFT_STATE_OFFERED) {
        event->state = GIFT_STATE_OFFER_AGAIN;
        event->months_left = 1;
    } else if (event->state == GIFT_STATE_OFFERED_AGAIN) {
        event->state = GIFT_STATE_OFFER_LAST;
        event->months_left = 1;
    } else {
        event->state = GIFT_STATE_TOO_LATE;
        c->process(c->user_data, event);
    }
    c->close_dialog(c->user_data);
}
