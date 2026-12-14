#pragma once

#include <stdint.h>

#include "events/EventQueries.h"
#include "scenario/PlayerRecord.h"

typedef struct DebtBailoutOperations {
    void *userData;
    void (*financeTotals)(void *);                                  /* 0x0045A990 */
    void (*financeTribute)(void *);                                 /* 0x0045A7B0 */
    void (*post)(void *, int32_t message);                           /* 0x004E0CF0 (m, 0, 0, 0, 0) */
    void (*reduceProsperity)(void *);                               /* 0x0046E840 */
    void (*scheduleFollowup)(void *, ScenarioEvent *e, int32_t linked, int16_t phrase); /* 0x0044C490 */
    void (*calledOff)(void *, ScenarioEvent *e);             /* 0x0044EF90 */
} DebtBailoutOperations;

typedef struct DebtBailoutState {
    CityRecord *players;                       /* 0x00EA1870 */
    const uint32_t *currentPlayer;         /* 0x00EAAC28 */
    const int32_t *bailoutAmount;          /* 0x00784C94 */
    const int32_t *difficulty;              /* 0x00E39080 */
    const int32_t *bailoutPercent;         /* 0x005D1960, by difficulty */
    uint32_t *eventPopup;                  /* 0x00E950DC */
    ScenarioEvent *events;           /* 0x00785D74, searched by 0x0044BB90 */
    const int32_t *eventCount;             /* 0x00785D70 */
    uint8_t *invasionSearchFlag;          /* 0x0078A634 */
    int32_t *currentEventIndex;           /* 0x005D9A40 */
} DebtBailoutState;

/* Complete typed C translation of Pharaoh.exe 0x004460B0: the first time the
   treasury is negative the kingdom bails the city out (message 0x73 with a
   prosperity cut, or 0x75 at rank 10); later debt warns once (0x74). A
   positive treasury clears the debt counters. With kingdom rating 0 the
   first pending kingdom invasion (flag 0x10) is launched. */
void CityDebtBailoutTick(const DebtBailoutState *s,
    const DebtBailoutOperations *o);
