/* Earthquake event progression. */
#include "pharaoh/events/earthquake_step.h"

#include <string.h>
#include "pharaoh/events/event_queries.h"

/* random & 15 -> crack front and step (native compare chain). */
static const int8_t fronts[16][3] = {
    {0, 0, -1}, {1, 1, 0}, {2, 0, 1}, {3, -1, 0},
    {0, 0, -1}, {0, -1, 0}, {0, 1, 0}, {1, 1, 0},
    {1, 0, -1}, {1, 0, 1}, {2, 0, 1}, {2, -1, 0},
    {2, 1, 0}, {3, -1, 0}, {3, 0, -1}, {3, 0, 1},
};

uint8_t pharaoh_earthquake_step(const PharaohEarthquakeStepState *s,
    const PharaohEarthquakeStepOperations *o, PharaohScenarioEvent *event)
{
    PharaohScenarioEarthquakeData *q = &event->data.earthquake;
    int32_t limit, front, x, y;
    uint16_t r;

    if (event->type != PHARAOH_EVENT_EARTHQUAKE) {
        return 0;
    }
    if (event->state == 0) {
        PharaohEventMessagePayload payload;
        int32_t tile;
        if (o->due(o->user_data, event, 0) == 0) {
            return 0;
        }
        event->is_active = 1;
        event->flags |= 4u;
        event->state = 1;
        q->duration = 0;
        q->ticks = 0;
        o->break_tile(o->user_data, q->locations[0], q->locations[1]);
        *s->event_popup = 1;
        memset(&payload, 0, sizeof payload);
        payload.caller_phrases[0] = 0xd8;
        payload.caller_phrases[1] = 0xd7;
        tile = *s->map_grid_start + q->locations[0] + q->locations[1] * 0xe4;
        payload.caller_message_kind = (uint16_t)o->announcement_text(o->user_data, event);
        o->build_payload(o->user_data, event, &payload);
        o->post(o->user_data, 0x105, tile, &payload);
        return 1;
    }
    if (event->state == 2) {
        return 0;
    }
    if (++q->ticks < q->delay) {
        return 1;
    }
    q->ticks = 0;
    limit = event->amount_runtime_value * 25;
    if (limit < 0x19) {
        limit = 0x19;
    }
    if (++q->duration >= limit) {
        event->state = 2;
        event->is_active = 0;
    }
    r = (uint16_t)(*s->random & 0x0fu);
    event->earthquake_step = (int16_t)r;
    front = fronts[r][0];
    x = q->locations[front * 2] + fronts[r][1];
    y = q->locations[front * 2 + 1] + fronts[r][2];
    if (x < 0) x = 0;
    if (x > *s->map_width - 1) x = *s->map_width - 1;
    if (y < 0) y = 0;
    if (y > *s->map_height - 1) y = *s->map_height - 1;
    if (o->tile_free(o->user_data, x, y) != 0) {
        q->locations[front * 2] = (int16_t)x;
        q->locations[front * 2 + 1] = (int16_t)y;
        o->break_tile(o->user_data, x, y);
    }
    return 1;
}
