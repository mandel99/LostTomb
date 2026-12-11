/* Monthly scenario event processing. */
#include "pharaoh/events/event_month_tick.h"

#include <string.h>

void pharaoh_events_month_tick(PharaohEventMonthTickContext *c)
{
    PharaohScenarioEventObject *const object = (PharaohScenarioEventObject *)(void *)c->manager;
    int32_t count;

    object->month_flag = 0;
    object->earthquake_due = 0;
    *c->invasion_search_flag = 0;
    for (int32_t i = 0;; ++i) {
        PharaohScenarioEvent *e;
        memcpy(&count, &object->table.count, sizeof count);
        if (i >= count) {
            break;
        }
        e = &object->table.events[i];
        if ((e->flags & 1u) == 0) {
            *c->current_event_index = i;
            pharaoh_event_process(c->actions, e);
        }
    }
    *c->current_event_index = -1;
    pharaoh_events_rearm_recurring(c->recurrence);
}
