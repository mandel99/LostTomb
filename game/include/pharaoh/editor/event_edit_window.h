#ifndef PHARAOH_EDITOR_EVENT_EDIT_WINDOW_H
#define PHARAOH_EDITOR_EVENT_EDIT_WINDOW_H

#include <stdint.h>

#include "pharaoh/events/event_queries.h"
#include "pharaoh/ui/custom_map_selection.h"

typedef struct PharaohEventEditOperations {
    void *user_data;
    void (*delete_event)(void *, int32_t id);                                  /* 0x00448E30 on 0x00785D70 */
    void (*close)(void *);                                                     /* 0x00448CF0 */
    void (*outer_panel)(void *, int32_t x, int32_t y, int32_t w, int32_t h);   /* 0x00536820 */
    void (*draw_catalog)(void *, int32_t group, int32_t entry, int32_t x, int32_t y, int32_t font, int32_t flags); /* 0x004CCBB0 */
    void (*draw_number)(void *, int32_t value, int32_t padding, const char *suffix, int32_t x, int32_t y,
        int32_t font, int32_t flags);                                          /* 0x004CCE00 */
    void (*draw_catalog_centered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t font, int32_t flags);                           /* 0x004CCB30 */
    void (*border)(void *, int32_t style, const PharaohNativeGenericButton *b, int32_t selected,
        int32_t dx, int32_t dy);                                               /* 0x004CD1A0 */
    void (*button_text)(void *, int32_t group, int32_t entry, const PharaohNativeGenericButton *b,
        int32_t font, int32_t color, int32_t dx, int32_t dy);                  /* 0x004CD240 */
    void (*button_text_left)(void *, int32_t group, int32_t entry, const PharaohNativeGenericButton *b,
        int32_t font, int32_t color, int32_t dx, int32_t dy);                  /* 0x004CD1F0 */
    void (*button_number)(void *, int32_t value, int32_t padding, const char *suffix,
        const PharaohNativeGenericButton *b, int32_t font, int32_t color, int32_t dx, int32_t dy); /* 0x004CD2E0 */
    void (*button_number_left)(void *, int32_t value, int32_t padding, const char *suffix,
        const PharaohNativeGenericButton *b, int32_t font, int32_t color, int32_t dx, int32_t dy); /* 0x004CD290 */
    void (*button_year)(void *, int32_t flag, int32_t year, const PharaohNativeGenericButton *b,
        int32_t font, int32_t color, int32_t dx, int32_t dy);                  /* 0x004CD340 */
    /* Event predicates (AL). */
    uint8_t (*is_festival)(void *, const PharaohScenarioEvent *e);             /* 0x00449690 festival request */
    uint8_t (*is_request_or_gift)(void *, const PharaohScenarioEvent *e);      /* 0x004496B0 request or gift */
    uint8_t (*has_subtypes)(void *, const PharaohScenarioEvent *e);            /* 0x00449640 subtype choices */
    uint8_t (*uses_route)(void *, const PharaohScenarioEvent *e);              /* 0x00449370 uses route */
    uint8_t (*has_route_kind)(void *, const PharaohScenarioEvent *e);          /* 0x00449380 route kind */
    uint8_t (*has_amount)(void *, const PharaohScenarioEvent *e);              /* 0x00449620 amount */
    uint8_t (*is_invasion)(void *, const PharaohScenarioEvent *e);             /* 0x00449630 invasion */
    uint8_t (*uses_resource)(void *, const PharaohScenarioEvent *e);           /* 0x004493B0 resource */
    uint8_t (*is_request_or_invasion)(void *, const PharaohScenarioEvent *e);  /* 0x004495D0 request or invasion */
    uint8_t (*has_phrase)(void *, const PharaohScenarioEvent *e);              /* 0x00449660 phrase number */
    uint8_t (*has_chain)(void *, const PharaohScenarioEvent *e);               /* 0x004495F0 chain */
    uint8_t (*is_military)(void *, const PharaohScenarioEvent *e);             /* 0x00449600 military request */
    int32_t (*subtype_group)(void *, const PharaohScenarioEvent *e);           /* 0x00449B30 */
    int32_t (*resource_group)(void *, const PharaohScenarioEvent *e);          /* 0x004495C0 */
    uint8_t (*resource_in_range)(void *, const PharaohScenarioEvent *e, int32_t resource); /* 0x00449550 */
    uint8_t (*link_distinct)(void *, const PharaohScenarioEvent *e, int32_t linked); /* 0x004496D0 */
} PharaohEventEditOperations;

typedef struct PharaohEventEditContext {
    PharaohScenarioEvent *events;                 /* 0x00785D74 */
    const int32_t *event_count;                   /* 0x00785D70 */
    const int32_t *selected;                      /* 0x0078A61C */
    const int32_t *origin_x, *origin_y;           /* 0x00E38DA8/0x00E38DA4 */
    int32_t *text_width;                          /* 0x00E20778 */
    const int32_t *focus;                         /* 0x007056C8, button index + 1 */
    const PharaohNativeGenericButton *buttons;    /* 0x005D9E20, 30 buttons */
    const char *number_suffix;                    /* 0x0057C048 */
    const int16_t *start_year;                    /* 0x007848D8 */
    const int32_t *font, *title_font;             /* 0x00F56F8C/0x00F56FB4 */
} PharaohEventEditContext;

/* Complete typed C translation of Pharaoh.exe 0x0044AAF0: the scenario
   editor's event window for the selected event (an empty one is deleted and
   the window closed first): type, sender, scheduling, date range, route,
   amount, invasion strength, resources, deadline, target, phrase and the
   four follow-up links with their reasons. No valid selection closes it. */
void pharaoh_event_edit_window_draw(const PharaohEventEditContext *c,
    const PharaohEventEditOperations *o);

#endif
