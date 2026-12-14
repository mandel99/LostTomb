#pragma once

#include "rendering/ImageDraw.h"
#include "rendering/SpriteCycle.h"

typedef struct WindowsDebugFrameContext {
    uint32_t *currentTime, *previousTime;
    const uint32_t *keysEnabled;
    const SpriteCycleClockView *clock;
    SpriteCycle **objectSprite, **frameSprite;
    ImageDrawContext *drawing;
    uint32_t (*currentTimeMs)(void); /* timeGetTime, IAT 0x0056F22C */
} WindowsDebugFrameContext;

/* Native 004E61F0. The two slots contain actual C objects and methods.
 * The virtual draw and orientation implementations require separate owners. */
void WindowsDebugFrameUpdate(
    const WindowsDebugFrameContext *context);
