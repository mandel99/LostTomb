/* Scenario event manager construction. */
#include "pharaoh/events/event_manager_init.h"

#include <string.h>

enum { EVENTS = 0x96, EVENT_BYTES = 0x7c };

static void put32(int32_t *p, int32_t v)
{
    memcpy(p, &v, sizeof v);
}

uint8_t *pharaoh_event_manager_construct(const PharaohEventManagerInitContext *c,
    uint8_t *manager)
{
    pharaoh_crt_ehvec_ctor(c->eh_host, manager + 4, EVENT_BYTES, EVENTS, c->construct_event,
        c->destroy_event, c->element_context);
    PharaohScenarioEventObject *const object = (PharaohScenarioEventObject *)(void *)manager;
    PharaohScenarioEvent *const invasion = &object->table.events[PHARAOH_SCENARIO_INVASION_DATA_EVENT];
    put32(&object->table.count, 0);
    put32(&object->selected_event, -1);
    put32(&object->list_scroll, 0);
    for (int32_t i = 0; i < EVENTS; ++i) {
        const int16_t id = (int16_t)i;
        memcpy(&object->table.events[i].id, &id, sizeof id);
    }
    pharaoh_editor_event_reset_invasion_data(invasion);
    invasion->type = 2;
    object->earthquake_due = 0;
    object->month_flag = 0;
    return manager;
}
