#pragma once

#include <stdint.h>

#include "events/EventManagerInit.h"
#include "events/RequestStatus.h"

typedef struct EventScanContext {
    ScenarioEvent *events;           /* 0x00785D74 */
    const int32_t *eventCount;             /* 0x00785D70 */
    ScenarioEventObject *manager;                       /* 0x00785D70 */
    const uint32_t *editorActive;          /* 0x00605A3C */
    const int16_t *entryPointX, *entryPointY; /* 0x00784C60/0x00784C62 */
    uint8_t *invasionSearchFlag;          /* 0x0078A634 */
    int32_t *currentEventIndex;           /* 0x005D9A40 */
    void *userData;
    void (*processInvasion)(void *, ScenarioEvent *event);   /* 0x00451540 */
    uint8_t (*earthquakeDue)(void *, ScenarioEvent *event);  /* 0x0044BE30 */
} EventScanContext;

/* Complete typed C translations of Pharaoh.exe entries. */
uint8_t *EventManagerStaticInit(const EventManagerInitContext *c,
    uint8_t *manager);                                                    /* 0x004483A0 */
int32_t RequestDispatchStatusSelf(const RequestStatusContext *c,
    int32_t index);                                                       /* 0x0044D500 */
void EventsProcessInvasions(EventScanContext *c);        /* 0x004464F0 */
void EventsCheckEarthquakes(EventScanContext *c);        /* 0x0044BCA0 */
