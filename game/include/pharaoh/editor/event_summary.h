#ifndef PHARAOH_EDITOR_EVENT_SUMMARY_H
#define PHARAOH_EDITOR_EVENT_SUMMARY_H

#include <stdint.h>

#include "pharaoh/events/event_queries.h"

typedef struct PharaohEventSummaryOperations {
    void *user_data;
    void (*select_text)(void *, int32_t group, int32_t entry);            /* 0x004CC110, sets 0x00E20768 */
    int32_t (*resource_group)(void *, const PharaohScenarioEvent *e);    /* 0x004495C0 */
    int32_t (*resource_minimum)(void *, const PharaohScenarioEvent *e);  /* 0x004493D0 */
    uint8_t (*has_chain)(void *, const PharaohScenarioEvent *e);         /* 0x004495F0 AL */
    uint8_t (*chains)(void *, const PharaohScenarioEvent *e);            /* 0x004496B0 AL */
    uint8_t (*has_followup)(void *, const PharaohScenarioEvent *e);      /* 0x00449600 AL */
    uint8_t (*has_amount)(void *, const PharaohScenarioEvent *e);        /* 0x00449620 AL */
    uint8_t (*resource_enabled)(void *, const PharaohScenarioEvent *e);  /* 0x004493B0 AL */
} PharaohEventSummaryOperations;

typedef struct PharaohEventSummaryContext {
    const PharaohScenarioEvent *events;   /* 0x00785D74 */
    const int32_t *event_count;           /* 0x00785D70 */
    const char **current_text;            /* 0x00E20768 */
    const char *empty_text;               /* 0x007027D4 */
    char *summary;                        /* 0x00785C40, cut at 40 characters */
} PharaohEventSummaryContext;

/* Complete typed C translation of Pharaoh.exe 0x00448F60 (fastcall event):
   the editor list line: month (or "** " for flag 0x10, "*N " / "*** " for
   follow-up events), "+year[-year]", the amount and the resource names. The
   native formats without bounds and then cuts the shared buffer at 40;
   here the text is built locally and only the first 40 bytes are stored. */
const char *pharaoh_event_summary_text(const PharaohEventSummaryContext *c,
    const PharaohEventSummaryOperations *o, const PharaohScenarioEvent *event);

#endif
