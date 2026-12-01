#ifndef PHARAOH_EVENTS_EVENT_MONTH_TICK_H
#define PHARAOH_EVENTS_EVENT_MONTH_TICK_H

#include <stdint.h>

#include "pharaoh/events/event_actions.h"
#include "pharaoh/events/event_recurrence.h"

typedef struct PharaohEventMonthTickContext {
    uint8_t *manager;                      /* thiscall receiver 0x00785D70 */
    PharaohEventActionContext *actions;    /* 0x0044C660 */
    PharaohEventRecurrenceContext *recurrence; /* 0x0044BC20 */
    uint8_t *invasion_search_flag;         /* 0x0078A634 */
    int32_t *current_event_index;          /* 0x005D9A40 */
} PharaohEventMonthTickContext;

/* Complete typed C translation of Pharaoh.exe 0x0044BA90: clear the manager's
   BYTEs +0x48B4/+0x48B5, process every event without flag 1 with the current
   index published, then re-arm recurring events. */
void pharaoh_events_month_tick(PharaohEventMonthTickContext *c);

#endif
