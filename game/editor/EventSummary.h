#pragma once

#include <stdint.h>

#include "events/EventQueries.h"

typedef struct EventSummaryOperations {
    void *userData;
    void (*selectText)(void *, int32_t group, int32_t entry);            /* 0x004CC110, sets 0x00E20768 */
    int32_t (*resourceGroup)(void *, const ScenarioEvent *e);    /* 0x004495C0 */
    int32_t (*resourceMinimum)(void *, const ScenarioEvent *e);  /* 0x004493D0 */
    uint8_t (*hasChain)(void *, const ScenarioEvent *e);         /* 0x004495F0 AL */
    uint8_t (*chains)(void *, const ScenarioEvent *e);            /* 0x004496B0 AL */
    uint8_t (*hasFollowup)(void *, const ScenarioEvent *e);      /* 0x00449600 AL */
    uint8_t (*hasAmount)(void *, const ScenarioEvent *e);        /* 0x00449620 AL */
    uint8_t (*resourceEnabled)(void *, const ScenarioEvent *e);  /* 0x004493B0 AL */
} EventSummaryOperations;

typedef struct EventSummaryContext {
    const ScenarioEvent *events;   /* 0x00785D74 */
    const int32_t *eventCount;           /* 0x00785D70 */
    const char **currentText;            /* 0x00E20768 */
    const char *emptyText;               /* 0x007027D4 */
    char *summary;                        /* 0x00785C40, cut at 40 characters */
} EventSummaryContext;

/* Complete typed C translation of Pharaoh.exe 0x00448F60 (fastcall event):
   the editor list line: month (or "** " for flag 0x10, "*N " / "*** " for
   follow-up events), "+year[-year]", the amount and the resource names. The
   native formats without bounds and then cuts the shared buffer at 40;
   here the text is built locally and only the first 40 bytes are stored. */
const char *EventSummaryText(const EventSummaryContext *c,
    const EventSummaryOperations *o, const ScenarioEvent *event);
