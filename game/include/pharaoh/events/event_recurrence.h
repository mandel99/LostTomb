#ifndef PHARAOH_EVENTS_EVENT_RECURRENCE_H
#define PHARAOH_EVENTS_EVENT_RECURRENCE_H

#include <stdint.h>

#include "pharaoh/events/event_queries.h"

typedef struct PharaohEventRecurrenceContext {
    const int32_t *event_count;          /* thiscall receiver +0 (0x00785D70) */
    PharaohScenarioEvent *events;        /* receiver +4 (0x00785D74), stride 0x7C */
    const int32_t *current_year;         /* 0x0078D7BC */
    const int16_t *start_year;           /* 0x007848D8 */
    const PharaohRandomGeneratorContext *random; /* 0x00448A90 inputs */
    int16_t civic_entry_x, civic_entry_y;
} PharaohEventRecurrenceContext;

/* Complete typed C translation of Pharaoh.exe 0x0044BC20: re-arm finished
   recurring events (flag 4, inactive). Yearly events (flag 2) reset and move
   their year by the elapsed scenario years; monthly ones (flag 0x10) reset
   when their month countdown BYTE +3 reaches zero. */
void pharaoh_events_rearm_recurring(PharaohEventRecurrenceContext *c);

#endif
