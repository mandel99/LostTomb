/* Gift scenario events. */
#include "commerce/ResourceIds.h"
#include "events/GiftEvent.h"
#include "scenario/PlayerRecord.h"

#include <stddef.h>
#include <string.h>
#include "ui/MessageIds.h"

/* Room for the gift: text base 0x111/0x115 (none), 0x10F/0x113 (some) with
   phrase B 0 or 7, or 0x10D (money) / 0x10B with phrase B 5. */
static void RoomPhrase(const ScenarioEvent *e, EventMessagePayload *p,
    int32_t room, int32_t amount, int32_t none, int32_t some)
{
    const uint16_t faction = e->senderFaction != 0;

    if (room < amount) {
        if (room < amount / 2) {
            p->unusedPhraseB = 0;
            p->callerPhrases[0] = (uint16_t)(none - faction);
        } else {
            p->unusedPhraseB = 7;
            p->callerPhrases[0] = (uint16_t)(some - faction);
        }
    } else {
        p->unusedPhraseB = 5;
        p->callerPhrases[0] = (uint16_t)((e->itemRuntimeValue == Deben ? 0x10d : 0x10b) - faction);
    }
}

static int32_t RoomFor(const GiftEventState *s, const GiftEventOperations *o,
    const ScenarioEvent *e)
{
    if (e->itemRuntimeValue == Deben) {
        return e->amountRuntimeValue;
    }
    return o->storeCapacity(o->userData, *s->currentPlayer, e->itemRuntimeValue) / 100;
}

void GiftEventProcess(const GiftEventState *s,
    const GiftEventOperations *o, ScenarioEvent *e)
{
    EventMessagePayload payload;
    const uint16_t faction = e->senderFaction != 0;
    int32_t linked, reason;

    if (e->state == GiftStateFinished) {
        return;
    }
    memset(&payload, 0, sizeof payload);
    payload.callerPhrases[1] = e->senderFaction == 0 ? 0x109 : 0x108;
    payload.callerMessageKind = (uint16_t)o->announcementText(o->userData, e);
    o->buildPayload(o->userData, e, &payload);
    if (e->state != GiftStateAccepted && e->state != GiftStateRefused &&
        e->state != GiftStateTooLate) {
        const int32_t amount = e->amountRuntimeValue;
        int32_t room;
        if (e->isActive == 0) {
            if ((e->flags & (EventFlagChainOnly | EventFlagByFavour)) != 0 || *s->year != e->yearRuntimeValue + *s->startYear
                    || *s->month != e->month) {
                return;
            }
            e->isActive = 1;
            room = RoomFor(s, o, e);
            if (room < amount && room < amount / 2) {
                e->monthsLeft = 1;
            }
            RoomPhrase(e, &payload, room, amount, 0x111, 0x10f);
            *s->eventPopup = 1;
            o->post(o->userData, MessageGift, e->id, &payload);
            e->state = (int16_t)(GiftStateOffered - (payload.unusedPhraseB != 0));
            return;
        }
        if (--e->monthsLeft > 0) {
            return;
        }
        room = RoomFor(s, o, e);
        if (e->state == GiftStateOffered) {
            RoomPhrase(e, &payload, room, amount, 0x111, 0x10f);
            *s->eventPopup = 1;
            o->post(o->userData, MessageGift, e->id, &payload);
            e->state = (int16_t)(GiftStateReminded - (payload.unusedPhraseB != 0));
        } else if (e->state == GiftStateReminded) {
            RoomPhrase(e, &payload, room, amount, 0x115, 0x113);
            *s->eventPopup = 1;
            o->post(o->userData, MessageGift, e->id, &payload);
            e->state = payload.unusedPhraseB != 0 ? GiftStateLastNoticeAlternative : GiftStateTooLate;
        }
        return;
    }
    *s->eventPopup = 1;
    if (e->state == GiftStateAccepted) {
        payload.unusedPhraseA = (uint16_t)e->amountRuntimeValue;
        if (e->itemRuntimeValue == Deben) {
            CityRecord *p =
                s->players + *s->currentPlayer;
            p->treasury = (int32_t)((uint32_t)p->treasury + (uint32_t)e->amountRuntimeValue);
            p->carriedIncomeCurrentYear += (uint32_t)e->amountRuntimeValue;
            payload.callerPhrases[0] = (uint16_t)(0x119 - faction);
        } else {
            const int16_t stored = (int16_t)o->storeAnywhere(o->userData, e->itemRuntimeValue,
                e->amountRuntimeValue * 100, 0);
            payload.callerPhrases[0] = (uint16_t)(0x117 - faction);
            payload.unusedPhraseA = (uint16_t)(int16_t)(stored / 100);
        }
        linked = e->onCompleted;
        reason = 0;
    } else if (e->state == GiftStateRefused) {
        payload.callerPhrases[0] = (uint16_t)(0x11d - faction);
        linked = e->onRefusal;
        reason = 1;
    } else {
        payload.callerPhrases[0] = (uint16_t)(0x115 - faction);
        linked = e->onTooLate;
        reason = 2;
    }
    o->post(o->userData, MessageGift, e->id, &payload);
    if (o->linkDistinct(o->userData, e, linked) != 0) {
        o->scheduleFollowup(o->userData, e, linked, (int16_t)o->reasonPhrase(o->userData, e, reason));
    }
    e->state = GiftStateFinished;
    e->isActive = 0;
    e->flags |= EventFlagFired;
}
