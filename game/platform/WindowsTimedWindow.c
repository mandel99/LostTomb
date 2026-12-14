/* Host of the timed window transition: window 4 waits for its deadline. */
#include "platform/WindowsTimedWindow.h"
#include "platform/WindowsClock.h"

#include <windows.h>
#include <mmsystem.h>

#include "runtime/TimedWindowTransition.h"

static int32_t deadlineTick, startedTick; /* 0x006FDCA8/0x006FDCAC */
static uint32_t nextWindowStorage, transitionValue; /* 0x006FDCA4/0x006FDCB0 */

static uint32_t ClockMs(void *data)
{
    (void)data;
    return WindowsTimeMs(); /* 0x0056F22C */
}

static TimedWindowTransitionContext Transition(uint8_t *window, uint8_t *redraw,
    const uint8_t *advance)
{
    return (TimedWindowTransitionContext){.deadlineTick = &deadlineTick,
        .startedTick = &startedTick, .advanceInput = advance, .currentWindowId = window,
        .nextWindowId = (const uint8_t *)(const void *)&nextWindowStorage,
        .redrawRequested = redraw, .clockUserData = NULL, .getTickCount = ClockMs};
}

void WindowsTimedWindowStart(uint8_t *window, uint8_t *redraw,
    uint32_t value, uint8_t nextWindow, int32_t durationMs)
{
    static const uint8_t noInput = 0;
    const TimedWindowTransitionContext t = Transition(window, redraw, &noInput);
    const TimedWindowTransitionStartContext start = {&t, &transitionValue,
        &nextWindowStorage};
    TimedWindowTransitionStart(&start, value, nextWindow, durationMs);
}

void WindowsTimedWindowFrame(uint8_t *window, uint8_t *redraw,
    uint8_t rightReleased)
{
    const TimedWindowTransitionContext t = Transition(window, redraw, &rightReleased);
    TimedWindowTransitionDispatch(&t);
}

uint32_t *WindowsTimedWindowValue(void)
{
    return &transitionValue;
}
