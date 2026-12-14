/* Scenario flood quality change event. */
#include "events/FloodChangeEvent.h"
#include "ui/MessageIds.h"

void FloodManagerOverrideNextFloodQuality(const FloodChangeState *s,
    const FloodChangeOperations *o, ScenarioEvent *event, int32_t increase)
{
    EventMessagePayload payload = {0};
    int32_t message;

    if (*s->editorActive == 1 || o->due(o->userData, 0) == 0) {
        return;
    }
    event->flags |= EventFlagFired;
    if (increase == 0) {
        o->reduceFlood(o->userData);
        payload.callerPhrases[1] = 0xf7;
        payload.callerPhrases[0] = 0xf8;
        payload.callerMessageKind = (uint16_t)o->announcementText(o->userData, event);
        message = MessageNilometerPredictionNoInundation;
    } else {
        o->increaseFlood(o->userData);
        payload.callerPhrases[1] = 0xfb;
        payload.callerPhrases[0] = 0xfc;
        payload.callerMessageKind = (uint16_t)o->announcementText(o->userData, event);
        message = MessageNilometerPredictionPerfect;
    }
    o->buildPayload(o->userData, event, &payload);
    *s->eventPopup = 1;
    o->post(o->userData, message, &payload);
    if (o->linkDistinct(o->userData, event, event->onCompleted) != 0) {
        o->scheduleFollowup(o->userData, event, event->onCompleted,
            (int16_t)o->reasonPhrase(o->userData, event, 0));
    }
}
