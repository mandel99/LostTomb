#pragma once

#include <stdint.h>

#include "commerce/EmpireQueries.h"
#include "events/EventQueries.h"
#include "scenario/RequestTravel.h"
#include "scenario/PlayerRecord.h"

typedef struct RequestStatusContext {
    ScenarioEvent *events;                 /* 0x00785D74 */
    const int32_t *eventCount;                   /* 0x00785D70 */
    const CityRecord *players;                       /* 0x00EA1870 */
    const uint32_t *currentPlayer;               /* 0x00EAAC28 */
    const uint8_t *routeKinds;                   /* 0x007770F0, BYTE per 0x144-byte route */
    const EmpireObjectRecord *objects;     /* 0x0077F748 */
    const EmpireCityRecord *cities;        /* 0x0077DE00 */
    EmpireRouteRecord *routes;             /* 0x00776FB0 */
    const RequestTravelContext *travel;    /* 0x0044C110 */
} RequestStatusContext;

/* Complete typed C translation of Pharaoh.exe 0x0044D520: for the
   `index`-th enabled active request, store its id and return id+1 when it can
   be dispatched; -1 short of goods or money; for a troop request (0x25) -2 to
   -6 by the missing army kind (sea route kind 2: -5/-6, else -3/-4). */
int32_t RequestDispatchStatus(const RequestStatusContext *c, int32_t index,
    int32_t *requestId);

/* Complete typed C translation of Pharaoh.exe 0x00449750 (thiscall on the
   event, ret 0x10): for an active troop request (type 1, item 0x25, state 5..7)
   report its route city, travel progress in percent (reversed when our side
   comes first, state 5 counting down) and whether the route is ours (kind 1).
   AL = 1 when reported. */
uint8_t RequestTroopProgress(const RequestStatusContext *c,
    const ScenarioEvent *event, int32_t *city, int32_t *percent, uint8_t *routeOurs,
    int32_t *extra);
