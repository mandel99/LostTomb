#ifndef PHARAOH_EVENTS_INVASION_EVENT_H
#define PHARAOH_EVENTS_INVASION_EVENT_H

#include <stdint.h>

#include "pharaoh/events/event_queries.h"

typedef struct PharaohInvasionEventOperations {
    void *user_data;
    uint8_t (*parent_by_favour)(void *, PharaohScenarioEvent *event);          /* 0x0044EF60 AL */
    void (*build_payload)(void *, PharaohScenarioEvent *event, PharaohEventMessagePayload *p); /* 0x0044E6F0 */
    uint8_t (*is_running)(void *, PharaohScenarioEvent *event);                /* 0x0044D700 AL */
    void (*post)(void *, int32_t message, int32_t a0, int32_t a1, PharaohEventMessagePayload *p); /* 0x004E0CF0 (.., 0) */
    void (*called_off)(void *, PharaohScenarioEvent *event);                   /* 0x0044EF90 */
    int32_t (*months_remaining)(void *, PharaohScenarioEvent *event);          /* 0x0044D750 */
    int32_t (*launch)(void *, int32_t kind, int32_t amount, int32_t route, int32_t target, int32_t id); /* 0x00446A30 */
    int32_t (*reason_phrase)(void *, PharaohScenarioEvent *event, int32_t reason); /* 0x0044FD30 */
    void (*schedule_followup)(void *, PharaohScenarioEvent *event, int32_t linked, int16_t phrase); /* 0x0044C490 */
    uint8_t (*due)(void *, PharaohScenarioEvent *event, int32_t mode);         /* 0x0044D680 AL */
} PharaohInvasionEventOperations;

typedef struct PharaohInvasionEventState {
    const uint8_t *players;            /* 0x00EA1870, stride 0x49D8, kingdom +0x42D8 */
    const uint32_t *current_player;    /* 0x00EAAC28 */
    uint32_t *event_popup;             /* 0x00E950DC */
    const int16_t *enemy_kind;         /* 0x007848FC */
    const int16_t *invasion_point;     /* 0x00775900 */
} PharaohInvasionEventState;

/* Complete typed C translation of Pharaoh.exe 0x00451540 (fastcall event):
   a running invasion (item 1 enemy, 2/3 kingdom troops, 4 Pharaoh's troops)
   is called off at kingdom >= 15 when sent by favour (0x78); on arrival it
   launches (0x00446A30), is marked handled and schedules its completion;
   1, 6, 12 and 24 months (or any due month > 1) before it warns once per
   stage (BYTE +0x57 bits 0x10/8/4/2/1). */
void pharaoh_invasion_event_process(const PharaohInvasionEventState *s,
    const PharaohInvasionEventOperations *o, PharaohScenarioEvent *event);

#endif
