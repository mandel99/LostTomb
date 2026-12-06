/* Recurring scenario events. */
#include "pharaoh/events/event_recurrence.h"

enum { EVENT_PENDING = 4, EVENT_YEARLY = 2, EVENT_MONTHLY = 0x10 };

static void reset(PharaohEventRecurrenceContext *c, PharaohScenarioEvent *e)
{
    (void)pharaoh_scenario_event_reset(e, c->random, c->civic_entry_x, c->civic_entry_y);
}

void pharaoh_events_rearm_recurring(PharaohEventRecurrenceContext *c)
{
    for (int32_t i = 0; i < *c->event_count; ++i) {
        PharaohScenarioEvent *e = &c->events[i];
        const uint32_t flags = e->flags;

        if ((flags & EVENT_PENDING) == 0 || e->is_active != 0) {
            continue;
        }
        if ((flags & EVENT_YEARLY) != 0) {
            e->flags = flags & ~(uint32_t)EVENT_PENDING;
            reset(c, e);
            e->year_runtime_value = (int16_t)(e->year_runtime_value +
                (int16_t)(*c->current_year - *c->start_year));
        } else if ((flags & EVENT_MONTHLY) != 0 && --e->month == 0) {
            e->flags &= ~(uint32_t)EVENT_PENDING;
            reset(c, e);
        }
    }
}
