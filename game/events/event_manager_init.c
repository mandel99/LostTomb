/* Scenario event manager construction. */
#include "pharaoh/events/event_manager_init.h"

#include <string.h>

enum { EVENTS = 0x96, EVENT_BYTES = 0x7c };

static void put32(uint8_t *p, size_t offset, int32_t v)
{
    memcpy(p + offset, &v, sizeof v);
}

uint8_t *pharaoh_event_manager_construct(const PharaohEventManagerInitContext *c,
    uint8_t *manager)
{
    pharaoh_crt_ehvec_ctor(c->eh_host, manager + 4, EVENT_BYTES, EVENTS, c->construct_event,
        c->destroy_event, c->element_context);
    put32(manager, 0, 0);
    put32(manager, 0x48ac, -1);
    put32(manager, 0x48b0, 0);
    for (int32_t i = 0; i < EVENTS; ++i) {
        const int16_t id = (int16_t)i;
        memcpy(manager + 4 + (size_t)i * EVENT_BYTES, &id, sizeof id);
    }
    pharaoh_editor_event_reset_invasion_data((PharaohScenarioEvent *)(void *)(manager + 0x43d4));
    manager[0x43d6] = 2;
    manager[0x48b4] = 0;
    manager[0x48b5] = 0;
    return manager;
}
