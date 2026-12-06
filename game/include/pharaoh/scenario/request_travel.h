#ifndef PHARAOH_SCENARIO_REQUEST_TRAVEL_H
#define PHARAOH_SCENARIO_REQUEST_TRAVEL_H
#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/events/event_queries.h"

typedef struct PharaohRequestTravelContext {
    const PharaohEmpireObjectRecord *objects; /* 0x0077F748, 200 x 98 bytes */
    const PharaohEmpireCityRecord *cities; /* 0x0077DE00, 61 x 106 bytes */
    PharaohEmpireRouteRecord *routes; /* 0x00776FB0, 50 x 324 bytes */
} PharaohRequestTravelContext;

/* Complete0044C110. Native ECX event pointer becomes a typed argument.
   The route search's flag mutations remain observable even when it fails. */
int32_t pharaoh_request_travel_months(const PharaohRequestTravelContext *,
    const PharaohScenarioEvent *event);
#endif
