/* Monthly scenario event processing. */
#include "events/EventMonthTick.h"

#include <string.h>

void EventsMonthTick(EventMonthTickContext *c)
{
    ScenarioEventObject *const object = (ScenarioEventObject *)(void *)c->manager;
    int32_t count;

    object->monthFlag = 0;
    object->earthquakeDue = 0;
    *c->invasionSearchFlag = 0;
    for (int32_t i = 0;; ++i) {
        ScenarioEvent *e;
        memcpy(&count, &object->table.count, sizeof count);
        if (i >= count) {
            break;
        }
        e = &object->table.events[i];
        if ((e->flags & 1u) == 0) {
            *c->currentEventIndex = i;
            EventProcess(c->actions, e);
        }
    }
    *c->currentEventIndex = -1;
    EventsRearmRecurring(c->recurrence);
}
