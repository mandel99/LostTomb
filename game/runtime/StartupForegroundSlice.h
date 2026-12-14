#pragma once

#include "ui/FrontMenuRender.h"
#include "runtime/FastForwardNote.h"
#include "runtime/SmackerWindowVideoStart.h"

#include <stdint.h>

typedef struct StartupForegroundSliceContext {
    uint8_t currentWindowId;
    uint8_t *windowUiRedraw;
    const uint8_t *nativeForegroundNoteGate;
    const FrontMenuRenderContext *frontMenu;
    const FastForwardNoteContext *foregroundNote;
    SmackerWindowVideoState *smackerVideo;
    const SmackerVideoDrawOperations *smackerDrawOperations;
    const int32_t *videoDialogOverlayActive;
    void *videoDialogOverlayUserData;
    void (*drawVideoDialogOverlay)(void *userData);
} StartupForegroundSliceContext;

/* Startup/video slice of native 0x004D75D0: windows 0, 0x13, and 0x3C. Other
   windows remain owned by the full, not-yet-translated dispatcher. */
void StartupForegroundSlice(
    const StartupForegroundSliceContext *context);
