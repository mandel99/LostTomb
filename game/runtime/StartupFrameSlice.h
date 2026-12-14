#pragma once

#include "runtime/InputTransientReset.h"
#include "runtime/MouseUpdate.h"
#include "runtime/ScreenBackgroundDispatch.h"
#include "runtime/StartupForegroundSlice.h"
#include "runtime/StartupWindowTransition.h"
#include "ui/ViewInvalidation.h"

typedef struct StartupFrameSliceContext {
    MouseUpdateState *mouseState;
    const MouseUpdateOperations *mouseOperations;
    SoundEffectRequestState *soundEffectState;
    const SoundEffectRequestOperations *soundEffectOperations;
    ScreenBackgroundDispatchContext *screenBackground;
    ViewState *viewState;
    StartupForegroundSliceContext *foreground;
    const StartupWindowTransitionContext *windowTransition;
    InputTransientResetState *transientInput;
} StartupFrameSliceContext;

/* Startup-window slice of native frame dispatcher 0x004D6B60. Preserves the
   observed mouse, background, view, foreground, window, transient-reset order.
   General simulation, cursor/audio maintenance, and final screen refresh stay
   with the not-yet-complete full dispatcher. */
void StartupFrameSlice(
    const StartupFrameSliceContext *context);
