#include "runtime/StartupFrameSlice.h"

#include "runtime/GraphicsRefresh.h"

void StartupFrameSlice(
    const StartupFrameSliceContext *context)
{
    ScreenBackgroundDispatchContext background =
        *context->screenBackground;
    StartupForegroundSliceContext foreground = *context->foreground;
    SmackerWindowVideoState *const video =
        context->windowTransition->video;
    const uint8_t windowId = video->graphicsRefreshState->currentWindowId;

    (void)MouseUpdate(context->mouseState,
        context->mouseOperations, context->soundEffectState,
        context->soundEffectOperations);

    background.currentWindowId = windowId;
    ScreenBackgroundDispatch(&background, 0);

    ViewInvalidateIfEditing(context->viewState);

    foreground.currentWindowId = windowId;
    StartupForegroundSlice(&foreground);

    StartupWindowTransitionDispatch(context->windowTransition);

    InputTransientReset(context->transientInput);
}
