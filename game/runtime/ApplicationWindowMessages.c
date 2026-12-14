#include "runtime/ApplicationWindowMessages.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "runtime/GraphicsRefresh.h"
#include "runtime/GraphicsStartup.h"

int32_t ApplicationWindowRecordCloseMessage(
    uint32_t message, uint8_t *nativeCloseState)
{
    if (message != WindowMessageClose) {
        return 0;
    }

    *nativeCloseState = NativeWindowCloseRequested;
    return 1;
}

int32_t ApplicationWindowHandlePaintMessage(
    uint32_t message, void *window,
    const ApplicationWindowPaintContext *context)
{
    if (message != WM_PAINT) {
        return 0;
    }

    PAINTSTRUCT paint;
    (void)BeginPaint((HWND)window, &paint);
    (void)EndPaint((HWND)window, &paint);
    GraphicsRefreshScreen(context->graphicsState,
        context->graphicsOperations, 1);
    *context->redrawRequested = 1;
    *context->cityRedrawRequested = 1;
    return 1;
}

int32_t ApplicationWindowHandleDestroyMessage(
    uint32_t message,
    const ApplicationWindowDestroyContext *context)
{
    if (message != WM_DESTROY) {
        return 0;
    }

    SmackVideoShutdown(context->videoShutdown);
    *context->nativeWindowSlot = NULL;
    GraphicsSessionRelease(context->graphicsState,
        context->graphicsOperations, 1);
    PostQuitMessage(0);
    return 1;
}

int32_t ApplicationWindowHandleMoveSizeMessage(
    uint32_t message,
    const ApplicationWindowMoveSizeContext *context)
{
    if (message != WM_MOVE && message != WM_SIZE) {
        return 0;
    }

    if (IsIconic((HWND)context->window) == 0) {
        ApplicationWindowClearPauseIfForeground(
            context->window, context->pausedState);
        *context->activationRefreshPending = 1;
    } else {
        ApplicationWindowPauseIfMinimized(context->window,
            context->pausedState, context->reportUserData,
            context->reportPaused);
    }

    if (context->fullscreenDisplayMode == 0) {
        RECT *const bounds = (RECT *)context->screenBounds;
        (void)GetClientRect((HWND)context->window, bounds);
        (void)ClientToScreen((HWND)context->window,
            (POINT *)&bounds->left);
        (void)ClientToScreen((HWND)context->window,
            (POINT *)&bounds->right);
    } else {
        context->screenBounds->left = 0;
        context->screenBounds->top = 0;
        context->screenBounds->right = GetSystemMetrics(SM_CXSCREEN);
        context->screenBounds->bottom = GetSystemMetrics(SM_CYSCREEN);
    }

    GraphicsRefreshScreen(context->graphicsState,
        context->graphicsOperations, 1);
    *context->cityRedrawRequested = 1;
    *context->redrawRequested = 1;
    return 1;
}

void ApplicationWindowClearPauseIfForeground(
    void *window, int32_t *pausedState)
{
    if (GetForegroundWindow() == (HWND)window) {
        *pausedState = 0;
    }
}

void ApplicationWindowPauseIfMinimized(
    void *window, int32_t *pausedState, void *reportUserData,
    void (*reportPaused)(void *userData))
{
    reportPaused(reportUserData);
    *pausedState = 1;
    (void)InvalidateRect((HWND)window, NULL, TRUE);
}

