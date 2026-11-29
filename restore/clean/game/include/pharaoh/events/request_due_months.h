#ifndef PHARAOH_EVENTS_REQUEST_DUE_MONTHS_H
#define PHARAOH_EVENTS_REQUEST_DUE_MONTHS_H

#include <stdint.h>

#include "pharaoh/events/event_queries.h"
#include "pharaoh/scenario/request_travel.h"

/* Complete typed C translation of Pharaoh.exe 0x0044C9A0 (thiscall on the
   event): months remaining minus BYTE +0x61 and the travel time (12 when
   none), plus 6, at least 1. */
int32_t pharaoh_request_months_until_due(const PharaohScenarioEvent *event,
    const PharaohEventCalendarView *calendar, const PharaohRequestTravelContext *travel);

#endif
