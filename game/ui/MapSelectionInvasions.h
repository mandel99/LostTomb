#pragma once

#include <stdint.h>

#include "events/EventQueries.h"


/* Complete typed C translations of native 0x0041E270 and 0x0041E3B0.
   The two former globals modified by the invasion iterator 0x0044BB90 are
   explicit: the event index 0x005D9A40 and the search flag 0x0078A634. */
void MapSelectionMarkLinkedEvents(
    ScenarioEventManager *events,
    ScenarioEvent *event, int32_t depth);
int32_t MapSelectionCountInvasions(
    ScenarioEventManager *events, int32_t *currentEventIndex,
    uint8_t *invasionSearchFlag);
