/* Earthquake event progression. */
#include "events/EarthquakeStep.h"

#include <string.h>
#include "events/EventQueries.h"
#include "ui/MessageIds.h"

/* random & 15 -> crack front and step (native compare chain). */
static const int8_t fronts[16][3] = {
    {0, 0, -1}, {1, 1, 0}, {2, 0, 1}, {3, -1, 0},
    {0, 0, -1}, {0, -1, 0}, {0, 1, 0}, {1, 1, 0},
    {1, 0, -1}, {1, 0, 1}, {2, 0, 1}, {2, -1, 0},
    {2, 1, 0}, {3, -1, 0}, {3, 0, -1}, {3, 0, 1},
};

uint8_t EarthquakeStep(const EarthquakeStepState *s,
    const EarthquakeStepOperations *o, ScenarioEvent *event)
{
    ScenarioEarthquakeData *q = &event->data.earthquake;
    int32_t limit, front, x, y;
    uint16_t r;

    if (event->type != EventEarthquake) {
        return 0;
    }
    if (event->state == 0) {
        EventMessagePayload payload;
        int32_t tile;
        if (o->due(o->userData, event, 0) == 0) {
            return 0;
        }
        event->isActive = 1;
        event->flags |= EventFlagFired;
        event->state = 1;
        q->duration = 0;
        q->ticks = 0;
        o->breakTile(o->userData, q->locations[0], q->locations[1]);
        *s->eventPopup = 1;
        memset(&payload, 0, sizeof payload);
        payload.callerPhrases[0] = 0xd8;
        payload.callerPhrases[1] = 0xd7;
        tile = *s->mapGridStart + q->locations[0] + q->locations[1] * 0xe4;
        payload.callerMessageKind = (uint16_t)o->announcementText(o->userData, event);
        o->buildPayload(o->userData, event, &payload);
        o->post(o->userData, MessageEarthquake, tile, &payload);
        return 1;
    }
    if (event->state == 2) {
        return 0;
    }
    if (++q->ticks < q->delay) {
        return 1;
    }
    q->ticks = 0;
    limit = event->amountRuntimeValue * 25;
    if (limit < 0x19) {
        limit = 0x19;
    }
    if (++q->duration >= limit) {
        event->state = 2;
        event->isActive = 0;
    }
    r = (uint16_t)(*s->random & 0x0fu);
    event->earthquakeStep = (int16_t)r;
    front = fronts[r][0];
    x = q->locations[front * 2] + fronts[r][1];
    y = q->locations[front * 2 + 1] + fronts[r][2];
    if (x < 0) x = 0;
    if (x > *s->mapWidth - 1) x = *s->mapWidth - 1;
    if (y < 0) y = 0;
    if (y > *s->mapHeight - 1) y = *s->mapHeight - 1;
    if (o->tileFree(o->userData, x, y) != 0) {
        q->locations[front * 2] = (int16_t)x;
        q->locations[front * 2 + 1] = (int16_t)y;
        o->breakTile(o->userData, x, y);
    }
    return 1;
}
