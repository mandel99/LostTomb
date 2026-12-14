#pragma once

#include <stdint.h>

typedef struct InitialWindowGeometryContext {
    int32_t displayMode;
    int32_t windowWidth, windowHeight;
    int32_t viewportWidth, viewportHeight;
    int32_t uiOriginX, uiOriginY;
    int32_t rgb565PitchBytes, hitWidth, hitHeight;
    uint32_t framebufferBytes;
    uint8_t displayModeStatus;
} InitialWindowGeometryContext;

/* Exact geometry sub-block at the start of original 0x004CF960.
 * Win32 window creation and the rest of that procedure are separate. */
void InitialWindowGeometry(int32_t settingsDisplayMode,
    InitialWindowGeometryContext *geometry);
