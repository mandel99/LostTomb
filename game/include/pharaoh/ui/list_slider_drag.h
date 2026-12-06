#ifndef PHARAOH_UI_LIST_SLIDER_DRAG_H
#define PHARAOH_UI_LIST_SLIDER_DRAG_H

#include <stdint.h>

typedef struct PharaohListSliderDragState {
    const int32_t *item_count;          /* 0x006059F8 */
    int32_t *scroll;                    /* 0x006059F4 */
    const uint8_t *left_down;           /* 0x00E38E00 */
    const int32_t *mouse_x, *mouse_y;   /* 0x00E38E34/0x00E38E30 */
    const int32_t *origin_x, *origin_y; /* 0x00E38DA8/0x00E38DA4 */
    uint8_t *redraw_requested;          /* 0x00E38DCA */
} PharaohListSliderDragState;

/* Complete typed C translation of Pharaoh.exe 0x004029D0: dragging the list
   scrollbar (x +0x1D0..+0x1F0, y +0x91..+300) sets the scroll position of a
   list longer than 12 items; returns 1 when handled. */
int32_t pharaoh_list_slider_drag(const PharaohListSliderDragState *s);

#endif
