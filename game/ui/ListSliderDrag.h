#pragma once

#include <stdint.h>

typedef struct ListSliderDragState {
    const int32_t *itemCount;          /* 0x006059F8 */
    int32_t *scroll;                    /* 0x006059F4 */
    const uint8_t *leftDown;           /* 0x00E38E00 */
    const int32_t *mouseX, *mouseY;   /* 0x00E38E34/0x00E38E30 */
    const int32_t *originX, *originY; /* 0x00E38DA8/0x00E38DA4 */
    uint8_t *redrawRequested;          /* 0x00E38DCA */
} ListSliderDragState;

/* Complete typed C translation of Pharaoh.exe 0x004029D0: dragging the list
   scrollbar (x +0x1D0..+0x1F0, y +0x91..+300) sets the scroll position of a
   list longer than 12 items; returns 1 when handled. */
int32_t ListSliderDrag(const ListSliderDragState *s);
