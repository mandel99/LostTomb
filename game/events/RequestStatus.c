/* Request dispatch status and troop request progress. */
#include "events/RequestStatus.h"

#include "commerce/EmpireQueries.h"
#include "scenario/PlayerRecord.h"

#include <stddef.h>
#include "events/EventQueries.h"
#include "events/EventActions.h"

enum { RequestMoney = 0x24, RequestResourceTroops = 0x25 };

static const ScenarioPlayerRuntime *Player(const RequestStatusContext *c)
{
    return (const ScenarioPlayerRuntime *)(const void *)c->players + *c->currentPlayer;
}

/* routeKinds views the empire route records from their kind field. */
static uint8_t RouteKind(const RequestStatusContext *c, int32_t route)
{
    return ((const EmpireRouteRecord *)(const void *)(c->routeKinds
        - offsetof(EmpireRouteRecord, kind)) + route)->kind;
}

int32_t RequestDispatchStatus(const RequestStatusContext *c, int32_t index,
    int32_t *requestId)
{
    int32_t n = 0;

    for (ScenarioEvent *e = ScenarioRequestNextActive(c->events, *c->eventCount,
            NULL); e != NULL; e = ScenarioRequestNextActive(c->events, *c->eventCount, e)) {
        const ScenarioPlayerRuntime *p;
        if (EventRecordIsEnabled0044d4c0((const uint8_t *)e) == 0) {
            continue;
        }
        if (n != index) {
            ++n;
            continue;
        }
        *requestId = e->id;
        p = Player(c);
        if (e->itemRuntimeValue == RequestMoney) {
            if (p->treasury <= e->amountRuntimeValue) {
                return -1;
            }
        } else if (e->itemRuntimeValue == RequestResourceTroops) {
            const int32_t route = e->routeRuntimeValue;
            if (route < 0 || route > 0x31 || RouteKind(c, route) != 2) {
                if (p->militaryCounts[PlayerCountLegionsOnLand] == 0) return -4;
                if (p->militaryCounts[PlayerCountLegionsReadyOnLand] == 0) return -3;
            } else {
                if (p->militaryCounts[PlayerCountWarships] == 0 &&
                    p->militaryCounts[PlayerCountLegionsOnShip] == 0) return -6;
                if (p->militaryCounts[PlayerCountWarshipsReady] == 0 &&
                    p->militaryCounts[PlayerCountLegionsReadyOnShip] == 0) return -5;
            }
            return -2;
        } else if ((int32_t)p->resourcesStored[e->itemRuntimeValue] < e->amountRuntimeValue * 100) {
            return -1;
        }
        return e->id + 1;
    }
    return 0;
}

uint8_t RequestTroopProgress(const RequestStatusContext *c,
    const ScenarioEvent *event, int32_t *city, int32_t *percent, uint8_t *routeOurs,
    int32_t *extra)
{
    uint8_t oursFirst = 0;
    int32_t months;

    *city = -1;
    *percent = 0;
    *routeOurs = 0;
    *extra = 0;
    if (event->type != EventRequest || event->isActive == 0 || event->itemRuntimeValue != RequestResourceTroops) {
        return 0;
    }
    (void)EmpireRouteFindForCity(c->objects, c->cities, c->routes,
        event->routeRuntimeValue, &oursFirst);
    *city = event->routeRuntimeValue;
    months = RequestTravelMonths(c->travel, event);
    if (months < 1) {
        months = 1;
    }
    if (event->state == RequestReceived) {
        *percent = 100 - event->monthsLeft * 100 / months;
    } else if (event->state >= RequestTroopsReturn &&
        event->state <= RequestTroopsReturnTooLate) {
        *percent = event->monthsLeft * 100 / months;
    } else {
        return 0;
    }
    if (*percent < 0) {
        *percent = 0;
    } else if (*percent > 100) {
        *percent = 100;
    }
    if (oursFirst != 0) {
        *percent = 100 - *percent;
    }
    *routeOurs = RouteKind(c, *city) == 1;
    *extra = 0;
    return 1;
}
