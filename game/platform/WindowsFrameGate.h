#pragma once

#include "runtime/FrameGate.h"
#include "runtime/GraphicsFrameRestore.h"

typedef struct WindowsFrameGate {
    GraphicsFrameRestoreContext restore;
    GraphicsFrameRestoreOperations restoreOperations;
    /* The live surface cells 0x00E39178/0x00E39174; a display mode change
       re-creates the surfaces. NULL keeps the restore copies. */
    void *const *frontSurfaceCell;
    void *const *backSurfaceCell;
    void *window;
    int32_t *pausedState;
    void *reportUserData;
    void (*reportPaused)(void *userData);
    const uint8_t *quitRequestedState;
    void *dispatchUserData;
    void (*dispatchFrame)(void *userData);
} WindowsFrameGate;

/* The caller supplies the game frame owner and initialized DirectDraw surfaces. */
void WindowsFrameGateBind(WindowsFrameGate *context,
    FrameGateState *state, FrameGateHooks *hooks);
