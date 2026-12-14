/* Recurring scenario events. */
#include "events/EventRecurrence.h"


static void Reset(EventRecurrenceContext *c, ScenarioEvent *e)
{
    (void)ScenarioEventReset(e, c->random, c->civicEntryX, c->civicEntryY);
}

void EventsRearmRecurring(EventRecurrenceContext *c)
{
    for (int32_t i = 0; i < *c->eventCount; ++i) {
        ScenarioEvent *e = &c->events[i];
        const uint32_t flags = e->flags;

        if ((flags & EventFlagFired) == 0 || e->isActive != 0) {
            continue;
        }
        if ((flags & EventFlagRecurring) != 0) {
            e->flags = flags & ~(uint32_t)EventFlagFired;
            Reset(c, e);
            e->yearRuntimeValue = (int16_t)(e->yearRuntimeValue +
                (int16_t)(*c->currentYear - *c->startYear));
        } else if ((flags & EventFlagByFavour) != 0 && --e->month == 0) {
            e->flags &= ~(uint32_t)EventFlagFired;
            Reset(c, e);
        }
    }
}
