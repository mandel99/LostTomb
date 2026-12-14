#pragma once

#include <stdint.h>

#include "events/EventQueries.h"
#include "ui/CustomMapSelection.h"

typedef struct EventEditOperations {
    void *userData;
    void (*deleteEvent)(void *, int32_t id);                                  /* 0x00448E30 on 0x00785D70 */
    void (*close)(void *);                                                     /* 0x00448CF0 */
    void (*outerPanel)(void *, int32_t x, int32_t y, int32_t w, int32_t h);   /* 0x00536820 */
    void (*drawCatalog)(void *, int32_t group, int32_t entry, int32_t x, int32_t y, int32_t font, int32_t flags); /* 0x004CCBB0 */
    void (*drawNumber)(void *, int32_t value, int32_t padding, const char *suffix, int32_t x, int32_t y,
        int32_t font, int32_t flags);                                          /* 0x004CCE00 */
    void (*drawCatalogCentered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t font, int32_t flags);                           /* 0x004CCB30 */
    void (*border)(void *, int32_t style, const NativeGenericButton *b, int32_t selected,
        int32_t dx, int32_t dy);                                               /* 0x004CD1A0 */
    void (*buttonText)(void *, int32_t group, int32_t entry, const NativeGenericButton *b,
        int32_t font, int32_t color, int32_t dx, int32_t dy);                  /* 0x004CD240 */
    void (*buttonTextLeft)(void *, int32_t group, int32_t entry, const NativeGenericButton *b,
        int32_t font, int32_t color, int32_t dx, int32_t dy);                  /* 0x004CD1F0 */
    void (*buttonNumber)(void *, int32_t value, int32_t padding, const char *suffix,
        const NativeGenericButton *b, int32_t font, int32_t color, int32_t dx, int32_t dy); /* 0x004CD2E0 */
    void (*buttonNumberLeft)(void *, int32_t value, int32_t padding, const char *suffix,
        const NativeGenericButton *b, int32_t font, int32_t color, int32_t dx, int32_t dy); /* 0x004CD290 */
    void (*buttonYear)(void *, int32_t flag, int32_t year, const NativeGenericButton *b,
        int32_t font, int32_t color, int32_t dx, int32_t dy);                  /* 0x004CD340 */
    /* Event predicates (AL). */
    uint8_t (*isFestival)(void *, const ScenarioEvent *e);             /* 0x00449690 festival request */
    uint8_t (*isRequestOrGift)(void *, const ScenarioEvent *e);      /* 0x004496B0 request or gift */
    uint8_t (*hasSubtypes)(void *, const ScenarioEvent *e);            /* 0x00449640 subtype choices */
    uint8_t (*usesRoute)(void *, const ScenarioEvent *e);              /* 0x00449370 uses route */
    uint8_t (*hasRouteKind)(void *, const ScenarioEvent *e);          /* 0x00449380 route kind */
    uint8_t (*hasAmount)(void *, const ScenarioEvent *e);              /* 0x00449620 amount */
    uint8_t (*isInvasion)(void *, const ScenarioEvent *e);             /* 0x00449630 invasion */
    uint8_t (*usesResource)(void *, const ScenarioEvent *e);           /* 0x004493B0 resource */
    uint8_t (*isRequestOrInvasion)(void *, const ScenarioEvent *e);  /* 0x004495D0 request or invasion */
    uint8_t (*hasPhrase)(void *, const ScenarioEvent *e);              /* 0x00449660 phrase number */
    uint8_t (*hasChain)(void *, const ScenarioEvent *e);               /* 0x004495F0 chain */
    uint8_t (*isMilitary)(void *, const ScenarioEvent *e);             /* 0x00449600 military request */
    int32_t (*subtypeGroup)(void *, const ScenarioEvent *e);           /* 0x00449B30 */
    int32_t (*resourceGroup)(void *, const ScenarioEvent *e);          /* 0x004495C0 */
    uint8_t (*resourceInRange)(void *, const ScenarioEvent *e, int32_t resource); /* 0x00449550 */
    uint8_t (*linkDistinct)(void *, const ScenarioEvent *e, int32_t linked); /* 0x004496D0 */
} EventEditOperations;

typedef struct EventEditContext {
    ScenarioEvent *events;                 /* 0x00785D74 */
    const int32_t *eventCount;                   /* 0x00785D70 */
    const int32_t *selected;                      /* 0x0078A61C */
    const int32_t *originX, *originY;           /* 0x00E38DA8/0x00E38DA4 */
    int32_t *textWidth;                          /* 0x00E20778 */
    const int32_t *focus;                         /* 0x007056C8, button index + 1 */
    const NativeGenericButton *buttons;    /* 0x005D9E20, 30 buttons */
    const char *numberSuffix;                    /* 0x0057C048 */
    const int16_t *startYear;                    /* 0x007848D8 */
    const int32_t *font, *titleFont;             /* 0x00F56F8C/0x00F56FB4 */
} EventEditContext;

/* Complete typed C translation of Pharaoh.exe 0x0044AAF0: the scenario
   editor's event window for the selected event (an empty one is deleted and
   the window closed first): type, sender, scheduling, date range, route,
   amount, invasion strength, resources, deadline, target, phrase and the
   four follow-up links with their reasons. No valid selection closes it. */
void EventEditWindowDraw(const EventEditContext *c,
    const EventEditOperations *o);
