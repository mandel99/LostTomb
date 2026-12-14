/* Scenario event manager construction. */
#include "events/EventManagerInit.h"

#include <string.h>

enum { Events = 0x96, EventBytes = 0x7c };

static void Put32(int32_t *p, int32_t v)
{
    memcpy(p, &v, sizeof v);
}

uint8_t *EventManagerConstruct(const EventManagerInitContext *c,
    uint8_t *manager)
{
    CrtEhvecCtor(c->ehHost, manager + 4, EventBytes, Events, c->constructEvent,
        c->destroyEvent, c->elementContext);
    ScenarioEventObject *const object = (ScenarioEventObject *)(void *)manager;
    ScenarioEvent *const invasion = &object->table.events[ScenarioInvasionDataEvent];
    Put32(&object->table.count, 0);
    Put32(&object->selectedEvent, -1);
    Put32(&object->listScroll, 0);
    for (int32_t i = 0; i < Events; ++i) {
        const int16_t id = (int16_t)i;
        memcpy(&object->table.events[i].id, &id, sizeof id);
    }
    EditorEventResetInvasionData(invasion);
    invasion->type = 2;
    object->earthquakeDue = 0;
    object->monthFlag = 0;
    return manager;
}
