#pragma once

#include <stdint.h>

typedef struct MenuButtonFrameOperations {
    void *userData;
    void (*drawSprite)(void *userData, int32_t image,
        int32_t x, int32_t y);
} MenuButtonFrameOperations;

/* Native 0x00536C30: tiled 16px button frame, selected art at image + 8. */
void MenuButtonFrameDraw(
    const MenuButtonFrameOperations *operations, int32_t baseImage,
    int32_t x, int32_t y, int32_t width, int32_t height, int32_t selected);
