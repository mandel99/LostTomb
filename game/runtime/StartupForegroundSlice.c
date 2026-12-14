#include "runtime/StartupForegroundSlice.h"

enum {
    StartupForegroundFrontMenu = 0x00,
    StartupForegroundSmackerVideo = 0x13,
    StartupForegroundLogo = 0x3c
};

void StartupForegroundSlice(
    const StartupForegroundSliceContext *context)
{
    if (context->currentWindowId == StartupForegroundFrontMenu) {
        FrontMenuRenderWindowZero(context->frontMenu);
    } else if (context->currentWindowId ==
            StartupForegroundSmackerVideo) {
        (void)SmackerVideoDraw(context->smackerVideo,
            context->smackerDrawOperations);
        if (*context->videoDialogOverlayActive != 0) {
            context->drawVideoDialogOverlay(
                context->videoDialogOverlayUserData);
        }
    } else if (context->currentWindowId != StartupForegroundLogo) {
        return;
    }

    *context->windowUiRedraw = 0;
    if (*context->nativeForegroundNoteGate != 0) {
        FastForwardNoteDraw(context->foregroundNote);
    }
}
