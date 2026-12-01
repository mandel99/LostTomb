#ifndef PHARAOH_EVENTS_EVENT_FOLLOWUP_H
#define PHARAOH_EVENTS_EVENT_FOLLOWUP_H

#include <stdint.h>

#include "pharaoh/events/event_queries.h"

typedef struct PharaohEventFollowupOperations {
    void *user_data;
    PharaohScenarioEvent *(*append)(void *, int32_t flags);                  /* 0x00448D10 on 0x00785D70 */
    void (*reset)(void *, PharaohScenarioEvent *event);                       /* 0x00448A90 */
    uint8_t (*resource_in_range)(void *, PharaohScenarioEvent *event, int32_t resource); /* 0x00449550 AL */
    uint8_t (*deferred_allows)(void *, int32_t id);                           /* 0x0044C430 AL */
    void (*process_invasion)(void *, PharaohScenarioEvent *event);           /* 0x00451540 */
    void (*process)(void *, PharaohScenarioEvent *event);                    /* 0x0044C660 */
} PharaohEventFollowupOperations;

typedef struct PharaohEventFollowupContext {
    const PharaohScenarioEvent *events;     /* 0x00785D74 */
    const int32_t *event_count;             /* 0x00785D70 */
    const int32_t *month;                   /* 0x0078D7C0 */
    const int32_t *year;                    /* 0x0078D7BC */
    const int32_t *start_year;              /* 0x007848D8 */
} PharaohEventFollowupContext;

/* Complete typed C translation of Pharaoh.exe 0x0044C490 (thiscall on the
   parent event, RET 8): clones template `template_id` into a new event
   (keeping its id), resets it with flags 8, inherits the parent's route and
   resource when compatible and in range, records the parent link and
   schedules it the template's year field in months from now. A zero delay
   processes it at once unless deferred. */
void pharaoh_event_schedule_followup(const PharaohEventFollowupContext *c,
    const PharaohEventFollowupOperations *o, const PharaohScenarioEvent *parent,
    int32_t template_id, int16_t reason);

#endif
