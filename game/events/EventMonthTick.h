#pragma once

#include <stdint.h>

#include "events/EventActions.h"
#include "events/EventRecurrence.h"

typedef struct EventMonthTickContext {
    ScenarioEventObject *manager;                      /* thiscall receiver 0x00785D70 */
    EventActionContext *actions;    /* 0x0044C660 */
    EventRecurrenceContext *recurrence; /* 0x0044BC20 */
    uint8_t *invasionSearchFlag;         /* 0x0078A634 */
    int32_t *currentEventIndex;          /* 0x005D9A40 */
} EventMonthTickContext;

/* Complete typed C translation of Pharaoh.exe 0x0044BA90: clear the manager's
   BYTEs +0x48B4/+0x48B5, process every event without flag 1 with the current
   index published, then re-arm recurring events. */
void EventsMonthTick(EventMonthTickContext *c);
