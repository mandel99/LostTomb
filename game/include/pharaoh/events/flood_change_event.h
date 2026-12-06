#ifndef PHARAOH_EVENTS_FLOOD_CHANGE_EVENT_H
#define PHARAOH_EVENTS_FLOOD_CHANGE_EVENT_H

#include <stdint.h>

#include "pharaoh/events/event_queries.h"

typedef struct PharaohFloodChangeOperations {
    void *user_data;
    uint8_t (*due)(void *, int32_t mode);                                   /* 0x0044D680 */
    void (*reduce_flood)(void *);                                           /* 0x004BED00 */
    void (*increase_flood)(void *);                                         /* 0x004BED40 */
    int32_t (*announcement_text)(void *, PharaohScenarioEvent *event);       /* 0x0044F660 */
    void (*build_payload)(void *, PharaohScenarioEvent *event, PharaohEventMessagePayload *p); /* 0x0044E6F0 */
    void (*post)(void *, int32_t message, PharaohEventMessagePayload *payload); /* 0x004E0CF0 (m, 0, 0, p, 0) */
    uint8_t (*link_distinct)(void *, PharaohScenarioEvent *event, int32_t linked); /* 0x004496D0 */
    int32_t (*reason_phrase)(void *, PharaohScenarioEvent *event, int32_t reason); /* 0x0044FD30 */
    void (*schedule_followup)(void *, PharaohScenarioEvent *event, int32_t linked, int16_t phrase); /* 0x0044C490 */
} PharaohFloodChangeOperations;

typedef struct PharaohFloodChangeState {
    const uint32_t *editor_active;   /* 0x00605A3C */
    uint32_t *event_popup;           /* 0x00E950DC */
} PharaohFloodChangeState;

/* Complete typed C translation of Pharaoh.exe 0x0044E7B0 (thiscall on the
   event, ret 4): a due flood event lowers (increase == 0) or raises the next
   flood, announces it (0x158/0x15D) and schedules its completion follow-up. */
void FloodManagerOverrideNextFloodQuality(const PharaohFloodChangeState *s,
    const PharaohFloodChangeOperations *o, PharaohScenarioEvent *event, int32_t increase);

#endif
