#include "runtime/FrameGate.h"

#include <stddef.h>

enum { FrameGateSurfaceLost = (int32_t)0x887601C2u };

bool FrameGateRun(
    const FrameGateState *state,
    const FrameGateHooks *hooks)
{
    bool surfaceLost = false;

    if (*state->frontSurface != NULL) {
        surfaceLost = hooks->surfaceIsLost(*state->frontSurface) ==
            FrameGateSurfaceLost;
    }
    if (!surfaceLost && *state->backSurface != NULL) {
        surfaceLost = hooks->surfaceIsLost(*state->backSurface) ==
            FrameGateSurfaceLost;
    }

    if (surfaceLost && hooks->restoreSurfaces(hooks->context) == 0) {
        hooks->pauseGame(hooks->context);
        return false;
    }

    if (*state->quitRequested == 1) {
        return false;
    }

    hooks->dispatchFrame(hooks->context);
    return true;
}
