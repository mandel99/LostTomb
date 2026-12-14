#pragma once

#include <stdint.h>

#include "events/EventQueries.h"
#include "scenario/PlayerRecord.h"

typedef struct InvasionEventOperations {
    void *userData;
    uint8_t (*parentByFavour)(void *, ScenarioEvent *event);          /* 0x0044EF60 AL */
    void (*buildPayload)(void *, ScenarioEvent *event, EventMessagePayload *p); /* 0x0044E6F0 */
    uint8_t (*isRunning)(void *, ScenarioEvent *event);                /* 0x0044D700 AL */
    void (*post)(void *, int32_t message, int32_t a0, int32_t a1, EventMessagePayload *p); /* 0x004E0CF0 (.., 0) */
    void (*calledOff)(void *, ScenarioEvent *event);                   /* 0x0044EF90 */
    int32_t (*monthsRemaining)(void *, ScenarioEvent *event);          /* 0x0044D750 */
    int32_t (*launch)(void *, int32_t kind, int32_t amount, int32_t route, int32_t target, int32_t id); /* 0x00446A30 */
    int32_t (*reasonPhrase)(void *, ScenarioEvent *event, int32_t reason); /* 0x0044FD30 */
    void (*scheduleFollowup)(void *, ScenarioEvent *event, int32_t linked, int16_t phrase); /* 0x0044C490 */
    uint8_t (*due)(void *, ScenarioEvent *event, int32_t mode);         /* 0x0044D680 AL */
} InvasionEventOperations;

typedef struct InvasionEventState {
    const CityRecord *players;            /* 0x00EA1870 */
    const uint32_t *currentPlayer;    /* 0x00EAAC28 */
    uint32_t *eventPopup;             /* 0x00E950DC */
    const int16_t *enemyKind;         /* 0x007848FC */
    const int16_t *invasionPoint;     /* 0x00775900 */
} InvasionEventState;

/* Complete typed C translation of Pharaoh.exe 0x00451540 (fastcall event):
   a running invasion (item 1 enemy, 2/3 kingdom troops, 4 Pharaoh's troops)
   is called off at kingdom >= 15 when sent by favour (0x78); on arrival it
   launches (0x00446A30), is marked handled and schedules its completion;
   1, 6, 12 and 24 months (or any due month > 1) before it warns once per
   stage (BYTE +0x57 bits 0x10/8/4/2/1). */
void InvasionEventProcess(const InvasionEventState *s,
    const InvasionEventOperations *o, ScenarioEvent *event);
