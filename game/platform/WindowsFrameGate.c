#include "platform/WindowsFrameGate.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ddraw.h>

#include "runtime/ApplicationWindowMessages.h"

static int32_t RestoreSurface(void *userData, void *surface)
{
    LPDIRECTDRAWSURFACE drawSurface = (LPDIRECTDRAWSURFACE)surface;
    (void)userData;
    return (int32_t)drawSurface->lpVtbl->Restore(drawSurface);
}

static int32_t SurfaceIsLost(void *surface)
{
    LPDIRECTDRAWSURFACE drawSurface = (LPDIRECTDRAWSURFACE)surface;
    return (int32_t)drawSurface->lpVtbl->IsLost(drawSurface);
}

static int32_t RestoreSurfaces(void *userData)
{
    const WindowsFrameGate *const context =
        (const WindowsFrameGate *)userData;
    GraphicsFrameRestoreContext restore = context->restore;
    if (context->frontSurfaceCell != NULL)
        restore.frontSurface = *context->frontSurfaceCell;
    if (context->backSurfaceCell != NULL)
        restore.backSurface = *context->backSurfaceCell;
    return GraphicsFrameRestoreSurfaces(&restore);
}

static void PauseGame(void *userData)
{
    const WindowsFrameGate *const context =
        (const WindowsFrameGate *)userData;
    ApplicationWindowPauseIfMinimized(context->window,
        context->pausedState, context->reportUserData,
        context->reportPaused);
}

static void DispatchFrame(void *userData)
{
    const WindowsFrameGate *const context =
        (const WindowsFrameGate *)userData;
    context->dispatchFrame(context->dispatchUserData);
}

void WindowsFrameGateBind(WindowsFrameGate *context,
    FrameGateState *state, FrameGateHooks *hooks)
{
    context->restoreOperations.userData = NULL;
    context->restoreOperations.restoreSurface = RestoreSurface;
    context->restore.operations = &context->restoreOperations;
    state->frontSurface = context->frontSurfaceCell != NULL ?
        context->frontSurfaceCell : &context->restore.frontSurface;
    state->backSurface = context->backSurfaceCell != NULL ?
        context->backSurfaceCell : &context->restore.backSurface;
    state->quitRequested = context->quitRequestedState;
    hooks->context = context;
    hooks->surfaceIsLost = SurfaceIsLost;
    hooks->restoreSurfaces = RestoreSurfaces;
    hooks->pauseGame = PauseGame;
    hooks->dispatchFrame = DispatchFrame;
}
