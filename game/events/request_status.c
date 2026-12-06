/* Request dispatch status and troop request progress. */
#include "pharaoh/events/request_status.h"

#include <stddef.h>
#include <string.h>

enum { REQUEST_MONEY = 0x24, REQUEST_TROOPS = 0x25, ROUTE_STRIDE = 0x144 };

static const uint8_t *player(const PharaohRequestStatusContext *c)
{
    return c->players + (size_t)*c->current_player * 0x49d8u;
}

static int32_t dword_at(const uint8_t *p, size_t offset)
{
    int32_t v;
    memcpy(&v, p + offset, sizeof v);
    return v;
}

int32_t pharaoh_request_dispatch_status(const PharaohRequestStatusContext *c, int32_t index,
    int32_t *request_id)
{
    int32_t n = 0;

    for (PharaohScenarioEvent *e = pharaoh_scenario_request_next_active(c->events, *c->event_count,
            NULL); e != NULL; e = pharaoh_scenario_request_next_active(c->events, *c->event_count, e)) {
        const int16_t *r = (const int16_t *)(const void *)e;
        const uint8_t *p;
        if (pharaoh_event_record_is_enabled_0044d4c0((const uint8_t *)e) == 0) {
            continue;
        }
        if (n != index) {
            ++n;
            continue;
        }
        *request_id = r[0];
        p = player(c);
        if (r[2] == REQUEST_MONEY) {
            if (dword_at(p, 0x0c) <= r[6]) {
                return -1;
            }
        } else if (r[2] == REQUEST_TROOPS) {
            const int32_t route = r[0x0e];
            if (route < 0 || route > 0x31 || c->route_kinds[route * ROUTE_STRIDE] != 2) {
                if (p[0x466b] == 0) return -4;
                if (p[0x4666] == 0) return -3;
            } else {
                if (p[0x4668] == 0 && p[0x466a] == 0) return -6;
                if (p[0x4669] == 0 && p[0x4665] == 0) return -5;
            }
            return -2;
        } else if (dword_at(p, 0x48f0 + (size_t)r[2] * 4u) < r[6] * 100) {
            return -1;
        }
        return r[0] + 1;
    }
    return 0;
}

uint8_t pharaoh_request_troop_progress(const PharaohRequestStatusContext *c,
    const PharaohScenarioEvent *event, int32_t *city, int32_t *percent, uint8_t *route_ours,
    int32_t *extra)
{
    uint8_t ours_first = 0;
    int32_t months;

    *city = -1;
    *percent = 0;
    *route_ours = 0;
    *extra = 0;
    if (event->type != 1 || event->is_active == 0 || event->item_runtime_value != REQUEST_TROOPS) {
        return 0;
    }
    (void)pharaoh_empire_route_find_for_city(c->objects, c->cities, c->routes,
        event->route_runtime_value, &ours_first);
    *city = event->route_runtime_value;
    months = pharaoh_request_travel_months(c->travel, event);
    if (months < 1) {
        months = 1;
    }
    if (event->state == 5) {
        *percent = 100 - event->months_left * 100 / months;
    } else if (event->state >= 6 && event->state <= 7) {
        *percent = event->months_left * 100 / months;
    } else {
        return 0;
    }
    if (*percent < 0) {
        *percent = 0;
    } else if (*percent > 100) {
        *percent = 100;
    }
    if (ours_first != 0) {
        *percent = 100 - *percent;
    }
    *route_ours = c->route_kinds[*city * ROUTE_STRIDE] == 1;
    *extra = 0;
    return 1;
}
