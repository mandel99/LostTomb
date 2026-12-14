/* Invasion event warnings and arrival. */
#include "events/InvasionEvent.h"

#include <string.h>
#include "scenario/PlayerRecord.h"
#include "ui/MessageIds.h"

/* [item - 1] = {phrase, message} for 1, 6, 12, 24 months and other due months. */
static const uint16_t warnings[5][4][2] = {
    {{187, MessageForeignArmyMonthsAway}, {177, MessageEgyptianArmyMonthsAway},
     {167, MessagePharaohArmyMonthsAway}, {260, MessageForeignArmyMonthsAway}},
    {{186, MessageForeignArmyMonthsAway}, {176, MessageEgyptianArmyMonthsAway},
     {166, MessagePharaohArmyMonthsAway}, {259, MessageForeignArmyMonthsAway}},
    {{185, MessageForeignArmyYearAway}, {175, MessageEgyptianArmyYearAway},
     {165, MessagePharaohArmyYearAway}, {258, MessageForeignArmyYearAway}},
    {{184, MessageForeignArmyYearsAway}, {174, MessageEgyptianArmyYearsAway},
     {164, MessagePharaohArmyYearsAway}, {257, MessageForeignArmyYearsAway}},
    {{183, MessageForeignArmyYearsAway}, {173, MessageEgyptianArmyYearsAway},
     {163, MessagePharaohArmyYearsAway}, {256, MessageForeignArmyYearsAway}},
};

void InvasionEventProcess(const InvasionEventState *s,
    const InvasionEventOperations *o, ScenarioEvent *e)
{
    EventMessagePayload payload;
    const int16_t item = e->itemRuntimeValue;
    int32_t months, stage, message = 0, kingdom;
    uint8_t bit;

    if ((e->flags & 4u) != 0) {
        return;
    }
    memset(&payload, 0, sizeof payload);
    switch (item) {
    case 1:
        payload.callerPhrases[1] = 0xb6;
        payload.callerMessageKind = 0xbe;
        break;
    case 2:
        payload.callerPhrases[1] = 0xac;
        payload.callerMessageKind = (uint16_t)((o->parentByFavour(o->userData, e) != 0) + 0xb4);
        break;
    case 3:
        payload.callerPhrases[1] = 0xa2;
        payload.callerMessageKind = (uint16_t)((o->parentByFavour(o->userData, e) != 0) + 0xaa);
        break;
    case 4:
        payload.callerPhrases[1] = 0xff;
        payload.callerMessageKind = 0x107;
        break;
    default:
        break;
    }
    o->buildPayload(o->userData, e, &payload);
    if (o->isRunning(o->userData, e) == 0) {
        return;
    }
    if (o->parentByFavour(o->userData, e) != 0
            && (kingdom = ((const ScenarioPlayerRuntime *)(const void *)s->players + *s->currentPlayer)->kingdomRating,
                kingdom >= 0x0f)) {
        *s->eventPopup = 1;
        o->post(o->userData, MessageAttackCalledOff, 0, 0, NULL);
        o->calledOff(o->userData, e);
        return;
    }
    months = o->monthsRemaining(o->userData, e);
    if (months == 0) {
        int32_t result = 0;
        uint8_t launched = 0;
        static const int32_t kinds[4] = {-1, 0x0c, 0x0c, 0x0d};
        static const uint16_t phrases[4] = {0xbc, 0xb2, 0xa8, 0x105};
        if (item >= 1 && item <= 4) {
            result = o->launch(o->userData, item == 1 ? *s->enemyKind : kinds[item - 1],
                e->amountRuntimeValue, e->routeRuntimeValue, e->attackTarget, e->id);
            if (result != 0) {
                *s->eventPopup = 1;
                launched = 1;
                if (item == 1) {
                    (void)o->reasonPhrase(o->userData, e, 0);
                }
                payload.callerPhrases[0] = phrases[item - 1];
            }
        }
        e->flags |= 4u;
        if (launched) {
            *s->eventPopup = 1;
            o->post(o->userData, MessageInvasionWarning, *s->invasionPoint, result, &payload);
        }
        o->scheduleFollowup(o->userData, e, e->onCompleted,
            (int16_t)o->reasonPhrase(o->userData, e, 0));
        return;
    }
    switch (months) {
    case 1: stage = 0; bit = 0x10; break;
    case 6: stage = 1; bit = 8; break;
    case 12: stage = 2; bit = 4; break;
    case 24: stage = 3; bit = 2; break;
    default:
        if (o->due(o->userData, e, 1) == 0 || months <= 1) {
            return;
        }
        stage = 4;
        bit = 1;
        break;
    }
    if (item >= 1 && item <= 4) {
        payload.callerPhrases[0] = warnings[stage][item - 1][0];
        message = warnings[stage][item - 1][1];
    }
    if ((bit & e->invasionWarningsShown) == 0) {
        e->invasionWarningsShown |= bit;
        *s->eventPopup = o->due(o->userData, e, 1) != 0;
        o->post(o->userData, message, 0, 0, &payload);
    }
}
