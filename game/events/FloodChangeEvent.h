#pragma once

#include <stdint.h>

#include "events/EventQueries.h"

typedef struct FloodChangeOperations {
    void *userData;
    uint8_t (*due)(void *, int32_t mode);                                   /* 0x0044D680 */
    void (*reduceFlood)(void *);                                           /* 0x004BED00 */
    void (*increaseFlood)(void *);                                         /* 0x004BED40 */
    int32_t (*announcementText)(void *, ScenarioEvent *event);       /* 0x0044F660 */
    void (*buildPayload)(void *, ScenarioEvent *event, EventMessagePayload *p); /* 0x0044E6F0 */
    void (*post)(void *, int32_t message, EventMessagePayload *payload); /* 0x004E0CF0 (m, 0, 0, p, 0) */
    uint8_t (*linkDistinct)(void *, ScenarioEvent *event, int32_t linked); /* 0x004496D0 */
    int32_t (*reasonPhrase)(void *, ScenarioEvent *event, int32_t reason); /* 0x0044FD30 */
    void (*scheduleFollowup)(void *, ScenarioEvent *event, int32_t linked, int16_t phrase); /* 0x0044C490 */
} FloodChangeOperations;

typedef struct FloodChangeState {
    const uint32_t *editorActive;   /* 0x00605A3C */
    uint32_t *eventPopup;           /* 0x00E950DC */
} FloodChangeState;

/* Complete typed C translation of Pharaoh.exe 0x0044E7B0 (thiscall on the
   event, ret 4): a due flood event lowers (increase == 0) or raises the next
   flood, announces it (0x158/0x15D) and schedules its completion follow-up. */
void FloodManagerOverrideNextFloodQuality(const FloodChangeState *s,
    const FloodChangeOperations *o, ScenarioEvent *event, int32_t increase);
