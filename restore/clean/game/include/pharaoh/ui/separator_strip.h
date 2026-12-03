#ifndef PHARAOH_UI_SEPARATOR_STRIP_H
#define PHARAOH_UI_SEPARATOR_STRIP_H

#include <stdint.h>

#include "pharaoh/ui/window_draw_operations.h"

/* Native 0x00536BA0: a strip of width_blocks 16-pixel pieces of image group
   0x00F56844 at (x, y): first piece +0x2A, last +0x30, middle pieces cycle
   +0x2B..+0x2F. The native also stores the piece position and image in the
   tile scratch cells D3B5E0/D3B5DC/D3B5C0, which every user rewrites before
   reading; they are not kept here. */
void pharaoh_ui_separator_strip_draw(const PharaohWindowDrawOperations *o,
    int32_t image_base, int32_t x, int32_t y, int32_t width_blocks);

#endif
