#include "runtime/ApplicationMessageLoop.h"

int32_t ApplicationMessageLoopRun(
    const ApplicationMessageLoopContext *context)
{
    MSG message = { 0 };

    for (;;) {
        if (PeekMessageA(&message, NULL, 0, 0, 0) == 0) {
            if (*context->nativeIdleFrameConditionFirst == 0 &&
                *context->nativeIdleFrameConditionSecond != 0) {
                (void)FrameGateRun(context->frameGateState,
                    context->frameGateHooks);
            } else {
                (void)WaitMessage();
            }
        } else {
            const BOOL messageResult =
                GetMessageA(&message, NULL, 0, 0);
            if (messageResult == 0) {
                break;
            }
            (void)TranslateMessage(&message);
            (void)DispatchMessageA(&message);
        }

        if (*context->postCloseMessageRequested == 1) {
            (void)PostMessageA(*context->window, WM_CLOSE, 0, 0);
            *context->postCloseMessageRequested = 0;
        }
    }

    return (int32_t)message.wParam;
}
