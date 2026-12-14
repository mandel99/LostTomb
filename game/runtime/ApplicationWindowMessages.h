#pragma once

#include <stdint.h>

#include "runtime/GraphicsRefresh.h"
#include "runtime/GraphicsStartup.h"
#include "runtime/SmackVideoShutdown.h"

enum {
    WindowMessageClose = 0x0010,
    NativeWindowCloseRequested = 3
};

/* Handles the native WM_CLOSE state write. The window procedure still runs
   its common DefWindowProcA path after this state update. */
int32_t ApplicationWindowRecordCloseMessage(
    uint32_t message, uint8_t *nativeCloseState);

typedef struct ApplicationWindowPaintContext {
    GraphicsRefreshState *graphicsState;
    const GraphicsRefreshOperations *graphicsOperations;
    uint8_t *redrawRequested;
    uint8_t *cityRedrawRequested;
} ApplicationWindowPaintContext;

typedef struct ApplicationWindowDestroyContext {
    void **nativeWindowSlot;
    GraphicsStartupState *graphicsState;
    const GraphicsStartupOperations *graphicsOperations;
    const SmackVideoShutdownContext *videoShutdown;
} ApplicationWindowDestroyContext;

typedef struct ApplicationWindowMoveSizeContext {
    void *window;
    int32_t fullscreenDisplayMode;
    int32_t *pausedState;
    int32_t *activationRefreshPending;
    uint8_t *redrawRequested;
    uint8_t *cityRedrawRequested;
    GraphicsWindowRect *screenBounds;
    GraphicsRefreshState *graphicsState;
    const GraphicsRefreshOperations *graphicsOperations;
    void *reportUserData;
    void (*reportPaused)(void *userData);
} ApplicationWindowMoveSizeContext;

/* Handles native WM_PAINT effects, then leaves return-value handling to the
   window procedure's shared DefWindowProcA path. */
int32_t ApplicationWindowHandlePaintMessage(
    uint32_t message, void *window,
    const ApplicationWindowPaintContext *context);

/* Handles native WM_DESTROY effects, then leaves return-value handling to the
   window procedure's shared DefWindowProcA path. */
int32_t ApplicationWindowHandleDestroyMessage(
    uint32_t message,
    const ApplicationWindowDestroyContext *context);

/* Handles the shared native WM_MOVE and WM_SIZE branch. */
int32_t ApplicationWindowHandleMoveSizeMessage(
    uint32_t message,
    const ApplicationWindowMoveSizeContext *context);


/* Original entries 0x004CFFC0 and 0x004CFF90. */
void ApplicationWindowClearPauseIfForeground(
    void *window, int32_t *pausedState);
void ApplicationWindowPauseIfMinimized(
    void *window, int32_t *pausedState, void *reportUserData,
    void (*reportPaused)(void *userData));
