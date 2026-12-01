#ifndef PHARAOH_EDITOR_EVENT_LIST_WINDOW_H
#define PHARAOH_EDITOR_EVENT_LIST_WINDOW_H

#include <stdint.h>

#include "pharaoh/events/event_queries.h"

typedef struct PharaohEditorButtonRect { int16_t x, y; uint8_t reserved[0x18]; } PharaohEditorButtonRect;

typedef struct PharaohEventListWindowOperations {
    void *user_data;
    void (*panel)(void *, int32_t x, int32_t y, int32_t w, int32_t h);                /* 0x00536820 */
    void (*border)(void *, int32_t style, const PharaohEditorButtonRect *b, int32_t selected,
        int32_t dx, int32_t dy);                                                     /* 0x004CD1A0 */
    void (*button_text)(void *, int32_t group, int32_t entry, const PharaohEditorButtonRect *b,
        int32_t font_id, uint16_t color, int32_t px, int32_t py);                    /* 0x004CD240 */
    const char *(*type_name)(void *, int32_t type);                                  /* 0x00448F20 */
    const char *(*summary)(void *, const PharaohScenarioEvent *event);              /* 0x00448F60 */
    void (*text)(void *, const char *text, int32_t x, int32_t y, int32_t font_id, uint16_t color); /* 0x004CC770 */
    void (*image_buttons)(void *, int32_t x, int32_t y, int32_t count);              /* 0x00425730, 0x005D9A48 */
    void (*scroll_dot)(void *);                                                      /* 0x004484B0 */
} PharaohEventListWindowOperations;

typedef struct PharaohEventListWindowState {
    const int32_t *origin_x, *origin_y;          /* 0x00E38DA8/0x00E38DA4 */
    uint8_t *mouse_handled;                      /* 0x00E38DC9 */
    const int32_t *focus;                        /* 0x007056C8 */
    const PharaohEditorButtonRect *new_button, *delete_button; /* 0x005D9BE0/0x005D9BFC */
    const PharaohEditorButtonRect *rows;         /* 0x005D9A90, 12 rows */
    const PharaohScenarioEvent *events;          /* 0x00785D74 */
    const int32_t *event_count;                  /* 0x00785D70 */
    const int32_t *scroll;                       /* 0x0078A620 */
    const int32_t *selected_id;                  /* 0x0078A61C */
    const int32_t *font_normal, *font_dim, *font_selected; /* 0x00F56F8C/0x00F56F94/0x00F56F9C */
} PharaohEventListWindowState;

/* Complete typed C translation of Pharaoh.exe 0x00448640: the scenario editor
   event list ("%2d %s %s" rows of id, type and summary). */
void pharaoh_event_list_window_draw(const PharaohEventListWindowState *s,
    const PharaohEventListWindowOperations *o);

#endif
