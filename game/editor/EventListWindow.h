#pragma once

#include <stdint.h>

#include "events/EventQueries.h"

typedef struct EditorButtonRect { int16_t x, y; uint8_t reserved[0x18]; } EditorButtonRect;

typedef struct EventListWindowOperations {
    void *userData;
    void (*panel)(void *, int32_t x, int32_t y, int32_t w, int32_t h);                /* 0x00536820 */
    void (*border)(void *, int32_t style, const EditorButtonRect *b, int32_t selected,
        int32_t dx, int32_t dy);                                                     /* 0x004CD1A0 */
    void (*buttonText)(void *, int32_t group, int32_t entry, const EditorButtonRect *b,
        int32_t fontId, uint16_t color, int32_t px, int32_t py);                    /* 0x004CD240 */
    const char *(*typeName)(void *, int32_t type);                                  /* 0x00448F20 */
    const char *(*summary)(void *, const ScenarioEvent *event);              /* 0x00448F60 */
    void (*text)(void *, const char *text, int32_t x, int32_t y, int32_t fontId, uint16_t color); /* 0x004CC770 */
    void (*imageButtons)(void *, int32_t x, int32_t y, int32_t count);              /* 0x00425730, 0x005D9A48 */
    void (*scrollDot)(void *);                                                      /* 0x004484B0 */
} EventListWindowOperations;

typedef struct EventListWindowState {
    const int32_t *originX, *originY;          /* 0x00E38DA8/0x00E38DA4 */
    uint8_t *mouseHandled;                      /* 0x00E38DC9 */
    const int32_t *focus;                        /* 0x007056C8 */
    const EditorButtonRect *newButton, *deleteButton; /* 0x005D9BE0/0x005D9BFC */
    const EditorButtonRect *rows;         /* 0x005D9A90, 12 rows */
    const ScenarioEvent *events;          /* 0x00785D74 */
    const int32_t *eventCount;                  /* 0x00785D70 */
    const int32_t *scroll;                       /* 0x0078A620 */
    const int32_t *selectedId;                  /* 0x0078A61C */
    const int32_t *fontNormal, *fontDim, *fontSelected; /* 0x00F56F8C/0x00F56F94/0x00F56F9C */
} EventListWindowState;

/* Complete typed C translation of Pharaoh.exe 0x00448640: the scenario editor
   event list ("%2d %s %s" rows of id, type and summary). */
void EventListWindowDraw(const EventListWindowState *s,
    const EventListWindowOperations *o);
