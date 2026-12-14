#include "events/GiftButtons.h"
#include "scenario/PlayerRecord.h"

#include <stddef.h>

enum {
    GiftDialogRefuse = 1,
    GiftDialogLater = 2,
    GiftDialogAccept = 4,
    GiftStateOffered = 1,
    GiftStateOfferAgain = 2,
    GiftStateOfferedAgain = 3,
    GiftStateOfferLast = 4,
    GiftStateAccepted = 6,
    GiftStateRefused = 7,
    GiftStateTooLate = 8,
    MessageRecordSize = 0x30
};

_Static_assert(sizeof(ScenarioEventManager) == 0x48ac,
    "native event object 0x00785D70");

/* Complete C translation of Pharaoh.exe 0x0044EDD0. */
ScenarioEvent *GiftForMessage(
    ScenarioEventManager *manager,
    const EventMessagePayload *payload)
{
    for (int32_t index = 0; index < manager->count; ++index) {
        ScenarioEvent *event = &manager->events[index];
        if (event->type == EventGiftFromPharaoh &&
            event->isActive != 0u &&
            (int16_t)payload->amount == event->amount.value &&
            (int16_t)payload->item == event->item.value) {
            event->id = (int16_t)index;
            return event;
        }
    }
    return NULL;
}

/* The shown message's payload with its unusedPhraseB word cleared. */
static ScenarioEvent *ShownGift(const GiftButtonContext *c)
{
    EventMessagePayload *payload = (EventMessagePayload *)(void *)
        (c->messagePayloads + MessageRecordSize * *c->shownMessage);
    payload->unusedPhraseB = 0;
    return GiftForMessage(c->manager, payload);
}

/* Complete C translation of Pharaoh.exe 0x0044EE30. */
void GiftAccept(const GiftButtonContext *c)
{
    ScenarioEvent *event;
    if ((*c->dialogFlags & GiftDialogAccept) == 0u) return;
    event = ShownGift(c);
    if (event == NULL) return;
    event->state = GiftStateAccepted;
    c->process(c->userData, event);
    c->closeDialog(c->userData);
    ((ScenarioPlayerRuntime *)(void *)c->players + *c->currentPlayer)
        ->giftReceived[event->item.value] = 1;
    c->determineResources(c->userData);
}

/* Complete C translation of Pharaoh.exe 0x0044EEA0. */
void GiftRefuse(const GiftButtonContext *c)
{
    ScenarioEvent *event;
    if ((*c->dialogFlags & GiftDialogRefuse) == 0u) return;
    event = ShownGift(c);
    if (event == NULL) return;
    event->state = GiftStateRefused;
    c->process(c->userData, event);
    c->closeDialog(c->userData);
}

/* Complete C translation of Pharaoh.exe 0x0044EEF0. */
void GiftLater(const GiftButtonContext *c)
{
    ScenarioEvent *event;
    if ((*c->dialogFlags & GiftDialogLater) == 0u) return;
    event = ShownGift(c);
    if (event == NULL) return;
    if (event->state == GiftStateOffered) {
        event->state = GiftStateOfferAgain;
        event->monthsLeft = 1;
    } else if (event->state == GiftStateOfferedAgain) {
        event->state = GiftStateOfferLast;
        event->monthsLeft = 1;
    } else {
        event->state = GiftStateTooLate;
        c->process(c->userData, event);
    }
    c->closeDialog(c->userData);
}
