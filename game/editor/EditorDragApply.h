#pragma once

#include <stdint.h>

typedef struct EditorDragApplyOperations {
    void *userData;
    void (*preview)(void *, int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t tool); /* 0x0046FEF0 */
    void (*paint)(void *, int32_t x, int32_t y);                                      /* 0x00478440 */
} EditorDragApplyOperations;

typedef struct EditorDragApplyState {
    const int32_t *dragging;              /* 0x006059E4 */
    const int32_t *cursorCell;           /* 0x00BCA300 */
    int32_t *dragMoved;                  /* 0x00605798 */
    const uint8_t *anchorLocked;         /* 0x00605A5C */
    int32_t *endCell;                    /* 0x00BCA2E4 */
    int32_t *endX, *endY;               /* 0x006059DC/0x006059D4 */
    const int32_t *cursorX, *cursorY;   /* 0x00BCA304/0x00BCA308 */
    const int32_t *startX, *startY;     /* 0x006059E0/0x006059D8 */
    const uint32_t *editorActive;        /* 0x00605A3C */
    const int32_t *tool;                  /* 0x006059E8 */
} EditorDragApplyState;

/* Complete typed C translation of Pharaoh.exe 0x00405D90: while dragging on a
   valid cell, track the end cell (unless locked) and preview the drag; in the
   editor only tools 5, 0x58, 0x59 and 0x5D preview, all others paint. */
void EditorDragApply(const EditorDragApplyState *s,
    const EditorDragApplyOperations *o);
