/* Small scenario event drivers. */
#include "events/EventWrappers.h"

#include <stdbool.h>
#include <string.h>
#include "events/EventQueries.h"

/* 0x004483A0: static constructor of the global manager 0x00785D70. */
uint8_t *EventManagerStaticInit(const EventManagerInitContext *c,
    uint8_t *manager)
{
    return EventManagerConstruct(c, manager);
}

/* 0x0044D500: the native passes its own argument slot as the id output. */
int32_t RequestDispatchStatusSelf(const RequestStatusContext *c,
    int32_t index)
{
    return RequestDispatchStatus(c, index, &index);
}

/* 0x004464F0: outside the editor, advance every invasion event. */
void EventsProcessInvasions(EventScanContext *c)
{
    if (*c->editorActive == 1) {
        return;
    }
    for (ScenarioEvent *e = ScenarioInvasionNext(c->events, *c->eventCount, NULL,
            false, c->invasionSearchFlag, c->currentEventIndex);
            e != NULL; e = ScenarioInvasionNext(c->events, *c->eventCount, e, false,
                c->invasionSearchFlag, c->currentEventIndex)) {
        c->processInvasion(c->userData, e);
    }
}

/* 0x0044BCA0 (thiscall on the manager): with a valid entry point outside the
   editor, the first due earthquake event (type 3) sets the earthquake flag. */
void EventsCheckEarthquakes(EventScanContext *c)
{
    ScenarioEventObject *const object = (ScenarioEventObject *)(void *)c->manager;
    int32_t count;

    if (*c->editorActive == 1 || *c->entryPointX == -1 || *c->entryPointY == -1) {
        return;
    }
    memcpy(&count, &object->table.count, sizeof count);
    for (int32_t i = 0; i < count; ++i) {
        ScenarioEvent *e = &object->table.events[i];
        if (e->type == EventEarthquake && c->earthquakeDue(c->userData, e) != 0) {
            object->earthquakeDue = 1;
            return;
        }
    }
}
