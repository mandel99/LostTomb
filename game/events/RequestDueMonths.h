#pragma once

#include <stdint.h>

#include "events/EventQueries.h"
#include "scenario/RequestTravel.h"

/* Complete typed C translation of Pharaoh.exe 0x0044C9A0 (thiscall on the
   event): months remaining minus BYTE +0x61 and the travel time (12 when
   none), plus 6, at least 1. */
int32_t RequestMonthsUntilDue(const ScenarioEvent *event,
    const EventCalendarView *calendar, const RequestTravelContext *travel);
