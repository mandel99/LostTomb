#ifndef PHARAOH_SIMULATION_DEBT_BAILOUT_H
#define PHARAOH_SIMULATION_DEBT_BAILOUT_H

#include <stdint.h>

#include "pharaoh/events/event_queries.h"

typedef struct PharaohDebtBailoutOperations {
    void *user_data;
    void (*finance_totals)(void *);                                  /* 0x0045A990 */
    void (*finance_tribute)(void *);                                 /* 0x0045A7B0 */
    void (*post)(void *, int32_t message);                           /* 0x004E0CF0 (m, 0, 0, 0, 0) */
    void (*reduce_prosperity)(void *);                               /* 0x0046E840 */
    void (*schedule_followup)(void *, PharaohScenarioEvent *e, int32_t linked, int16_t phrase); /* 0x0044C490 */
    void (*called_off)(void *, PharaohScenarioEvent *e);             /* 0x0044EF90 */
} PharaohDebtBailoutOperations;

typedef struct PharaohDebtBailoutState {
    uint8_t *players;                       /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;         /* 0x00EAAC28 */
    const int32_t *bailout_amount;          /* 0x00784C94 */
    const int32_t *difficulty;              /* 0x00E39080 */
    const int32_t *bailout_percent;         /* 0x005D1960, by difficulty */
    uint32_t *event_popup;                  /* 0x00E950DC */
    PharaohScenarioEvent *events;           /* 0x00785D74, searched by 0x0044BB90 */
    const int32_t *event_count;             /* 0x00785D70 */
    uint8_t *invasion_search_flag;          /* 0x0078A634 */
    int32_t *current_event_index;           /* 0x005D9A40 */
} PharaohDebtBailoutState;

/* Complete typed C translation of Pharaoh.exe 0x004460B0: the first time the
   treasury is negative the kingdom bails the city out (message 0x73 with a
   prosperity cut, or 0x75 at rank 10); later debt warns once (0x74). A
   positive treasury clears the debt counters. With kingdom rating 0 the
   first pending kingdom invasion (flag 0x10) is launched. */
void pharaoh_city_debt_bailout_tick(const PharaohDebtBailoutState *s,
    const PharaohDebtBailoutOperations *o);

#endif
