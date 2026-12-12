/* Small scenario event drivers. */
#include "pharaoh/events/event_wrappers.h"

#include <stdbool.h>
#include <string.h>
#include "pharaoh/events/event_queries.h"

/* 0x004483A0: static constructor of the global manager 0x00785D70. */
uint8_t *pharaoh_event_manager_static_init(const PharaohEventManagerInitContext *c,
    uint8_t *manager)
{
    return pharaoh_event_manager_construct(c, manager);
}

/* 0x0044D500: the native passes its own argument slot as the id output. */
int32_t pharaoh_request_dispatch_status_self(const PharaohRequestStatusContext *c,
    int32_t index)
{
    return pharaoh_request_dispatch_status(c, index, &index);
}

/* 0x004464F0: outside the editor, advance every invasion event. */
void pharaoh_events_process_invasions(PharaohEventScanContext *c)
{
    if (*c->editor_active == 1) {
        return;
    }
    for (PharaohScenarioEvent *e = pharaoh_scenario_invasion_next(c->events, *c->event_count, NULL,
            false, c->invasion_search_flag, c->current_event_index);
            e != NULL; e = pharaoh_scenario_invasion_next(c->events, *c->event_count, e, false,
                c->invasion_search_flag, c->current_event_index)) {
        c->process_invasion(c->user_data, e);
    }
}

/* 0x0044BCA0 (thiscall on the manager): with a valid entry point outside the
   editor, the first due earthquake event (type 3) sets the earthquake flag. */
void pharaoh_events_check_earthquakes(PharaohEventScanContext *c)
{
    PharaohScenarioEventObject *const object = (PharaohScenarioEventObject *)(void *)c->manager;
    int32_t count;

    if (*c->editor_active == 1 || *c->entry_point_x == -1 || *c->entry_point_y == -1) {
        return;
    }
    memcpy(&count, &object->table.count, sizeof count);
    for (int32_t i = 0; i < count; ++i) {
        PharaohScenarioEvent *e = &object->table.events[i];
        if (e->type == PHARAOH_EVENT_EARTHQUAKE && c->earthquake_due(c->user_data, e) != 0) {
            object->earthquake_due = 1;
            return;
        }
    }
}
