/* Monthly scenario event processing. */
#include "pharaoh/events/event_month_tick.h"

#include <string.h>

void pharaoh_events_month_tick(PharaohEventMonthTickContext *c)
{
    int32_t count;

    c->manager[0x48b5] = 0;
    c->manager[0x48b4] = 0;
    *c->invasion_search_flag = 0;
    for (int32_t i = 0;; ++i) {
        PharaohScenarioEvent *e;
        memcpy(&count, c->manager, sizeof count);
        if (i >= count) {
            break;
        }
        e = (PharaohScenarioEvent *)(void *)(c->manager + 4 + (size_t)i * 0x7c);
        if ((e->flags & 1u) == 0) {
            *c->current_event_index = i;
            pharaoh_event_process(c->actions, e);
        }
    }
    *c->current_event_index = -1;
    pharaoh_events_rearm_recurring(c->recurrence);
}
