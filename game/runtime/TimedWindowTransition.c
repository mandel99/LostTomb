#include "runtime/TimedWindowTransition.h"
#include "ui/WindowIds.h"

#include <string.h>

static int32_t SignedTickFromNativeBits(uint32_t tickBits)
{
    int32_t tick;
    memcpy(&tick, &tickBits, sizeof(tick));
    return tick;
}

void TimedWindowTransitionStart(
    const TimedWindowTransitionStartContext *context,
    uint32_t transitionValue, uint8_t nextWindowId,
    int32_t durationMs)
{
    const TimedWindowTransitionContext *const transition =
        context->transition;
    const int32_t currentTick = SignedTickFromNativeBits(
        transition->getTickCount(transition->clockUserData));
    *context->transitionValue = transitionValue;
    *transition->startedTick = currentTick;
    *transition->deadlineTick = SignedTickFromNativeBits(
        (uint32_t)currentTick + (uint32_t)durationMs);
    *context->nextWindowStorage = nextWindowId;
    *transition->currentWindowId = WindowTimedTransition;
    *transition->redrawRequested = 1;
}

void TimedWindowTransitionDispatch(
    const TimedWindowTransitionContext *context)
{
    const int32_t currentTick = SignedTickFromNativeBits(
        context->getTickCount(context->clockUserData));

    if (*context->deadlineTick < currentTick ||
        *context->advanceInput != 0) {
        *context->redrawRequested = 1;
        *context->currentWindowId = *context->nextWindowId;
    }
}
