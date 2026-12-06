#ifndef PHARAOH_EVENTS_REQUEST_STATUS_H
#define PHARAOH_EVENTS_REQUEST_STATUS_H

#include <stdint.h>

#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/events/event_queries.h"
#include "pharaoh/scenario/request_travel.h"

typedef struct PharaohRequestStatusContext {
    PharaohScenarioEvent *events;                 /* 0x00785D74 */
    const int32_t *event_count;                   /* 0x00785D70 */
    const uint8_t *players;                       /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;               /* 0x00EAAC28 */
    const uint8_t *route_kinds;                   /* 0x007770F0, BYTE per 0x144-byte route */
    const PharaohEmpireObjectRecord *objects;     /* 0x0077F748 */
    const PharaohEmpireCityRecord *cities;        /* 0x0077DE00 */
    PharaohEmpireRouteRecord *routes;             /* 0x00776FB0 */
    const PharaohRequestTravelContext *travel;    /* 0x0044C110 */
} PharaohRequestStatusContext;

/* Complete typed C translation of Pharaoh.exe 0x0044D520: for the
   `index`-th enabled active request, store its id and return id+1 when it can
   be dispatched; -1 short of goods or money; for a troop request (0x25) -2 to
   -6 by the missing army kind (sea route kind 2: -5/-6, else -3/-4). */
int32_t pharaoh_request_dispatch_status(const PharaohRequestStatusContext *c, int32_t index,
    int32_t *request_id);

/* Complete typed C translation of Pharaoh.exe 0x00449750 (thiscall on the
   event, ret 0x10): for an active troop request (type 1, item 0x25, state 5..7)
   report its route city, travel progress in percent (reversed when our side
   comes first, state 5 counting down) and whether the route is ours (kind 1).
   AL = 1 when reported. */
uint8_t pharaoh_request_troop_progress(const PharaohRequestStatusContext *c,
    const PharaohScenarioEvent *event, int32_t *city, int32_t *percent, uint8_t *route_ours,
    int32_t *extra);

#endif
