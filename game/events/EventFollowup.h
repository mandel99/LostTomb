#pragma once

#include <stdint.h>

#include "events/EventQueries.h"

typedef struct EventFollowupOperations {
    void *userData;
    ScenarioEvent *(*append)(void *, int32_t flags);                  /* 0x00448D10 on 0x00785D70 */
    void (*reset)(void *, ScenarioEvent *event);                       /* 0x00448A90 */
    uint8_t (*resourceInRange)(void *, ScenarioEvent *event, int32_t resource); /* 0x00449550 AL */
    uint8_t (*deferredAllows)(void *, int32_t id);                           /* 0x0044C430 AL */
    void (*processInvasion)(void *, ScenarioEvent *event);           /* 0x00451540 */
    void (*process)(void *, ScenarioEvent *event);                    /* 0x0044C660 */
} EventFollowupOperations;

typedef struct EventFollowupContext {
    const ScenarioEvent *events;     /* 0x00785D74 */
    const int32_t *eventCount;             /* 0x00785D70 */
    const int32_t *month;                   /* 0x0078D7C0 */
    const int32_t *year;                    /* 0x0078D7BC */
    const int32_t *startYear;              /* 0x007848D8 */
} EventFollowupContext;

/* Complete typed C translation of Pharaoh.exe 0x0044C490 (thiscall on the
   parent event, RET 8): clones template `templateId` into a new event
   (keeping its id), resets it with flags 8, inherits the parent's route and
   resource when compatible and in range, records the parent link and
   schedules it the template's year field in months from now. A zero delay
   processes it at once unless deferred. */
void EventScheduleFollowup(const EventFollowupContext *c,
    const EventFollowupOperations *o, const ScenarioEvent *parent,
    int32_t templateId, int16_t reason);
