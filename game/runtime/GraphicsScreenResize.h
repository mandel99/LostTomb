#pragma once

#include <stdint.h>

#include "assets/SpritePixelLoading.h"
#include "runtime/CityView.h"
#include "runtime/GraphicsStartup.h"
#include "ui/SidebarLayout.h"

typedef struct GraphicsScreenMemoryOperations {
    void *userData;
    void *(*allocate)(void *userData, uint32_t byteCount); /* 0x00561B68 */
    void (*release)(void *userData, void *allocation);      /* 0x00561BDC */
} GraphicsScreenMemoryOperations;

typedef struct GraphicsScreenResizeContext {
    const int32_t *renderWidth;            /* 0x00E38DB0 */
    const int32_t *renderHeight;           /* 0x00E38DAC */
    SidebarClipPositions *sidebarPositions;
    const SpritePixelLoadContext *spritePixelContext;
    uint8_t **spritePixels;                /* 0x01265170 */
    uint8_t **softwareFramebuffer;         /* 0x00E92E1C */
    CityViewContext *cityView;
    const GraphicsScreenMemoryOperations *memoryOperations;
    int32_t viewportWithoutSidebar;
} GraphicsScreenResizeContext;

void GraphicsScreenResize(
    const GraphicsScreenResizeContext *context);
