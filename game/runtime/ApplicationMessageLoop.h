#pragma once

#include "runtime/FrameGate.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <stdint.h>

typedef struct ApplicationMessageLoopContext {
    const HWND *window;
    const int32_t *nativeIdleFrameConditionFirst;
    const int32_t *nativeIdleFrameConditionSecond;
    uint8_t *postCloseMessageRequested;
    const FrameGateState *frameGateState;
    const FrameGateHooks *frameGateHooks;
} ApplicationMessageLoopContext;

/* Recreates the Win32 message/frame-pump portion of native 0x00413ED0.
   The native teardown after WM_QUIT remains a separate startup owner. */
int32_t ApplicationMessageLoopRun(
    const ApplicationMessageLoopContext *context);
