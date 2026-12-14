#pragma once

#include <stdint.h>
#include "runtime/GraphicsStartup.h"
#include "runtime/StatusLogFormat.h"

typedef struct GraphicsFrameRestoreOperations {
    void *userData;
    int32_t (*restoreSurface)(void *userData, void *surface);
} GraphicsFrameRestoreOperations;

typedef struct GraphicsFrameRestoreContext {
    void *frontSurface;
    void *backSurface;
    StatusLogFormatState *statusState;
    const StatusLogFormatOperations *statusOperations;
    const GraphicsFrameRestoreOperations *operations;
} GraphicsFrameRestoreContext;

/* Native entry 0x004CFFE0. */
int32_t GraphicsFrameRestoreSurfaces(
    const GraphicsFrameRestoreContext *context);

typedef struct GraphicsFramePresentOperations {
    void *userData;
    int32_t (*blit)(void *userData, void *destinationSurface,
        const GraphicsWindowRect *destination,
        void *sourceSurface, const GraphicsWindowRect *source,
        uint32_t flags, void *effects);
    int32_t (*blitFast)(void *userData, void *destinationSurface,
        int32_t x, int32_t y, void *sourceSurface,
        const GraphicsWindowRect *source, uint32_t flags);
} GraphicsFramePresentOperations;

typedef struct GraphicsFramePresentContext {
    void *frontSurface;
    void *backSurface;
    const GraphicsWindowRect *screenBounds; /* 0x00E39130 */
    int32_t screenWidth; /* 0x00E38DB0 */
    int32_t screenHeight; /* 0x00E38DAC */
    int32_t useFastBlit; /* 0x00E38E5C */
    const GraphicsFramePresentOperations *operations;
} GraphicsFramePresentContext;

/* Complete typed translation of native 0x004D03F0. */
void GraphicsFramePresent(
    const GraphicsFramePresentContext *context);
