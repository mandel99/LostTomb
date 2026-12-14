#pragma once

#include <stdint.h>
#include "runtime/StartupAssetLoading.h"

typedef struct TitleMenuBackgroundContext {
    StartupAssetState *assetState;
    const StartupAssetOperations *operations;
    uint32_t screenWidth;  /* 0x00E38DB0 */
    uint32_t screenHeight; /* 0x00E38DAC */
    uint32_t backgroundImage; /* 0x00F55C24 */
    int32_t imageX; /* 0x00E38DA8 */
    int32_t imageY; /* 0x00E38DA4 */
} TitleMenuBackgroundContext;

typedef struct TitleMenuRedrawState {
    TitleMenuBackgroundContext *background;
    uint8_t *redrawRequested;
} TitleMenuRedrawState;

/* Native entry 0x00520AB0, used by the screen dispatcher for window 0. */
void TitleMenuBackgroundDraw(
    const TitleMenuBackgroundContext *context,
    int32_t skipSurfaceClear);

/* The window-0 branch extracted from native redraw dispatcher 0x004D71C0.
   The caller resolves the native screen-selection override before entry. */
int32_t TitleMenuRedrawWindowZero(
    TitleMenuRedrawState *state, int32_t forceRedraw);
