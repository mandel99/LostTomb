#pragma once
#include "commerce/EmpireQueries.h"
#include "events/EventQueries.h"

typedef struct RequestTravelContext {
    const EmpireObjectRecord *objects; /* 0x0077F748, 200 x 98 bytes */
    const EmpireCityRecord *cities; /* 0x0077DE00, 61 x 106 bytes */
    EmpireRouteRecord *routes; /* 0x00776FB0, 50 x 324 bytes */
} RequestTravelContext;

/* Complete0044C110. Native ECX event pointer becomes a typed argument.
   The route search's flag mutations remain observable even when it fails. */
int32_t RequestTravelMonths(const RequestTravelContext *,
    const ScenarioEvent *event);
