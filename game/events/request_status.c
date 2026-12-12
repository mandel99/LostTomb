/* Request dispatch status and troop request progress. */
#include "pharaoh/events/request_status.h"

#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/scenario/player_record.h"

#include <stddef.h>
#include "pharaoh/events/event_queries.h"
#include "pharaoh/events/event_actions.h"

enum { REQUEST_MONEY = 0x24, REQUEST_TROOPS = 0x25 };

static const PharaohScenarioPlayerRuntime *player(const PharaohRequestStatusContext *c)
{
    return (const PharaohScenarioPlayerRuntime *)(const void *)c->players + *c->current_player;
}

/* route_kinds views the empire route records from their kind field. */
static uint8_t route_kind(const PharaohRequestStatusContext *c, int32_t route)
{
    return ((const PharaohEmpireRouteRecord *)(const void *)(c->route_kinds
        - offsetof(PharaohEmpireRouteRecord, kind)) + route)->kind;
}

int32_t pharaoh_request_dispatch_status(const PharaohRequestStatusContext *c, int32_t index,
    int32_t *request_id)
{
    int32_t n = 0;

    for (PharaohScenarioEvent *e = pharaoh_scenario_request_next_active(c->events, *c->event_count,
            NULL); e != NULL; e = pharaoh_scenario_request_next_active(c->events, *c->event_count, e)) {
        const PharaohScenarioPlayerRuntime *p;
        if (pharaoh_event_record_is_enabled_0044d4c0((const uint8_t *)e) == 0) {
            continue;
        }
        if (n != index) {
            ++n;
            continue;
        }
        *request_id = e->id;
        p = player(c);
        if (e->item_runtime_value == REQUEST_MONEY) {
            if (p->treasury <= e->amount_runtime_value) {
                return -1;
            }
        } else if (e->item_runtime_value == REQUEST_TROOPS) {
            const int32_t route = e->route_runtime_value;
            if (route < 0 || route > 0x31 || route_kind(c, route) != 2) {
                if (p->military_counts[PHARAOH_PLAYER_COUNT_LEGIONS_ON_LAND] == 0) return -4;
                if (p->military_counts[PHARAOH_PLAYER_COUNT_LEGIONS_READY_ON_LAND] == 0) return -3;
            } else {
                if (p->military_counts[PHARAOH_PLAYER_COUNT_WARSHIPS] == 0 &&
                    p->military_counts[PHARAOH_PLAYER_COUNT_LEGIONS_ON_SHIP] == 0) return -6;
                if (p->military_counts[PHARAOH_PLAYER_COUNT_WARSHIPS_READY] == 0 &&
                    p->military_counts[PHARAOH_PLAYER_COUNT_LEGIONS_READY_ON_SHIP] == 0) return -5;
            }
            return -2;
        } else if ((int32_t)p->resources_stored[e->item_runtime_value] < e->amount_runtime_value * 100) {
            return -1;
        }
        return e->id + 1;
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
    if (event->type != PHARAOH_EVENT_REQUEST || event->is_active == 0 || event->item_runtime_value != REQUEST_TROOPS) {
        return 0;
    }
    (void)pharaoh_empire_route_find_for_city(c->objects, c->cities, c->routes,
        event->route_runtime_value, &ours_first);
    *city = event->route_runtime_value;
    months = pharaoh_request_travel_months(c->travel, event);
    if (months < 1) {
        months = 1;
    }
    if (event->state == PHARAOH_REQUEST_RECEIVED) {
        *percent = 100 - event->months_left * 100 / months;
    } else if (event->state >= PHARAOH_REQUEST_TROOPS_RETURN &&
        event->state <= PHARAOH_REQUEST_TROOPS_RETURN_TOO_LATE) {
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
    *route_ours = route_kind(c, *city) == 1;
    *extra = 0;
    return 1;
}
