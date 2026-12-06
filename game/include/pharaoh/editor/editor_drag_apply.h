#ifndef PHARAOH_EDITOR_EDITOR_DRAG_APPLY_H
#define PHARAOH_EDITOR_EDITOR_DRAG_APPLY_H

#include <stdint.h>

typedef struct PharaohEditorDragApplyOperations {
    void *user_data;
    void (*preview)(void *, int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t tool); /* 0x0046FEF0 */
    void (*paint)(void *, int32_t x, int32_t y);                                      /* 0x00478440 */
} PharaohEditorDragApplyOperations;

typedef struct PharaohEditorDragApplyState {
    const int32_t *dragging;              /* 0x006059E4 */
    const int32_t *cursor_cell;           /* 0x00BCA300 */
    int32_t *drag_moved;                  /* 0x00605798 */
    const uint8_t *anchor_locked;         /* 0x00605A5C */
    int32_t *end_cell;                    /* 0x00BCA2E4 */
    int32_t *end_x, *end_y;               /* 0x006059DC/0x006059D4 */
    const int32_t *cursor_x, *cursor_y;   /* 0x00BCA304/0x00BCA308 */
    const int32_t *start_x, *start_y;     /* 0x006059E0/0x006059D8 */
    const uint32_t *editor_active;        /* 0x00605A3C */
    const int32_t *tool;                  /* 0x006059E8 */
} PharaohEditorDragApplyState;

/* Complete typed C translation of Pharaoh.exe 0x00405D90: while dragging on a
   valid cell, track the end cell (unless locked) and preview the drag; in the
   editor only tools 5, 0x58, 0x59 and 0x5D preview, all others paint. */
void pharaoh_editor_drag_apply(const PharaohEditorDragApplyState *s,
    const PharaohEditorDragApplyOperations *o);

#endif
