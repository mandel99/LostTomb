#pragma once

#include "core/StaticObjects.h"

#include <stdint.h>

typedef struct GraphicsRefreshState {
    /* The display-transition cell 0x005E06B0 owned by the graphics session. */
    const uint32_t *skipRefresh;
    int32_t smackerVideoPlaying; /* 0x00F54054 */
    int32_t smackerUsesFrontSurface; /* 0x00E92E04 */
    uint8_t currentWindowId; /* 0x00E38DDA */
    int32_t hailstormCountdown; /* 0x0078D7A0 */
    int32_t refreshAccumulatedMs; /* 0x00E92E08 */
    uint8_t forceRefresh; /* 0x00E38DC8 */
    uint32_t lastRefreshTick; /* 0x00E36C88 */
    ScreenFade *screenFade; /* 0x006DE518 */
} GraphicsRefreshState;

typedef struct GraphicsRefreshOperations {
    void *userData;
    uint32_t (*timeGetTime)(void *userData); /* 0x0056F22C */
    void (*screenFadeStep)(void *userData, ScreenFade *fade,
                             int32_t bufferIndex); /* 0x004D0650 */
    void (*presentGraphics)(void *userData); /* 0x004D03F0 */
    void (*drawSidebarBackground)(void *userData); /* 0x0051E990 */
} GraphicsRefreshOperations;

/* Original entry 0x004D0040. Returns the wrapping DWORD tick delta. */
uint32_t GraphicsMillisSinceLast(
    GraphicsRefreshState *state,
    const GraphicsRefreshOperations *operations);

/* Original entry 0x004D05F0. Its final step is an explicit typed operation
   because the native 0x004D0650 raster update remains a separate function. */
void ScreenFadeStart(
    GraphicsRefreshState *state, int32_t bufferIndex,
    int32_t steps, int32_t level, int32_t jitter, int32_t mode,
    const GraphicsRefreshOperations *operations);

/* Original entry 0x004D0280. The present, sidebar draw, and fade-step calls
   are typed endpoints; timing, gates, counters, and refresh order are C. */
void GraphicsRefreshScreen(
    GraphicsRefreshState *state,
    const GraphicsRefreshOperations *operations,
    int32_t forceRefresh);
