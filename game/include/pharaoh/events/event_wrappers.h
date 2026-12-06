#ifndef PHARAOH_EVENTS_EVENT_WRAPPERS_H
#define PHARAOH_EVENTS_EVENT_WRAPPERS_H

#include <stdint.h>

#include "pharaoh/events/event_manager_init.h"
#include "pharaoh/events/request_status.h"

typedef struct PharaohEventScanContext {
    PharaohScenarioEvent *events;           /* 0x00785D74 */
    const int32_t *event_count;             /* 0x00785D70 */
    uint8_t *manager;                       /* 0x00785D70 */
    const uint32_t *editor_active;          /* 0x00605A3C */
    const int16_t *entry_point_x, *entry_point_y; /* 0x00784C60/0x00784C62 */
    uint8_t *invasion_search_flag;          /* 0x0078A634 */
    int32_t *current_event_index;           /* 0x005D9A40 */
    void *user_data;
    void (*process_invasion)(void *, PharaohScenarioEvent *event);   /* 0x00451540 */
    uint8_t (*earthquake_due)(void *, PharaohScenarioEvent *event);  /* 0x0044BE30 */
} PharaohEventScanContext;

/* Complete typed C translations of Pharaoh.exe entries. */
uint8_t *pharaoh_event_manager_static_init(const PharaohEventManagerInitContext *c,
    uint8_t *manager);                                                    /* 0x004483A0 */
int32_t pharaoh_request_dispatch_status_self(const PharaohRequestStatusContext *c,
    int32_t index);                                                       /* 0x0044D500 */
void pharaoh_events_process_invasions(PharaohEventScanContext *c);        /* 0x004464F0 */
void pharaoh_events_check_earthquakes(PharaohEventScanContext *c);        /* 0x0044BCA0 */

#endif
