#include "runtime/GraphicsRefresh.h"

#include <string.h>

enum {
    HailstormWindowId = 5,
    HailstormRefreshPeriod = 0x88,
    GraphicsRefreshIntervalMs = 0x32,
    HailstormFadeBufferIndex = 1,
    HailstormFadeSteps = 15,
    HailstormFadeLevel = 0,
    HailstormFadeJitter = 1,
    HailstormFadeMode = 0,
    HailstormFadeStepCount = 8,
    WindowFadeBufferIndex = 1,
    WindowFadeSteps = 1,
    WindowFadeLevel = 0,
    WindowFadeJitter = 0,
    WindowFadeMode = 1,
    WindowId1 = 1,
    WindowId3 = 3,
    WindowId30 = 30,
    WindowId31 = 31,
    WindowId32 = 32,
    WindowId73 = 73
};

static int32_t WindowDrawsSidebarBackground(uint8_t windowId)
{
    switch (windowId) {
    case WindowId1:
    case WindowId3:
    case WindowId30:
    case WindowId31:
    case WindowId32:
    case WindowId73:
        return 1;
    default:
        return 0;
    }
}

uint32_t GraphicsMillisSinceLast(
    GraphicsRefreshState *state,
    const GraphicsRefreshOperations *operations)
{
    const uint32_t currentTick = operations->timeGetTime(
        operations->userData);
    const uint32_t elapsed = currentTick - state->lastRefreshTick;
    state->lastRefreshTick = currentTick;
    return elapsed;
}

void ScreenFadeStart(
    GraphicsRefreshState *state, int32_t bufferIndex,
    int32_t steps, int32_t level, int32_t jitter, int32_t mode,
    const GraphicsRefreshOperations *operations)
{
    if (steps < 0) {
        state->screenFade->steps = 0;
    } else if (steps > 15) {
        state->screenFade->steps = 15;
    } else {
        state->screenFade->steps = steps;
    }
    state->screenFade->level = level;
    state->screenFade->jitter = (uint8_t)jitter;
    state->screenFade->mode = mode;
    operations->screenFadeStep(operations->userData,
        state->screenFade, bufferIndex);
}

static void ScreenFadeStartForHailstorm(
    GraphicsRefreshState *state,
    const GraphicsRefreshOperations *operations)
{
    ScreenFadeStart(state, HailstormFadeBufferIndex,
        HailstormFadeSteps, HailstormFadeLevel,
        HailstormFadeJitter, HailstormFadeMode,
        operations);
}

static void ScreenFadeStartForWindow(
    GraphicsRefreshState *state,
    const GraphicsRefreshOperations *operations)
{
    ScreenFadeStart(state, WindowFadeBufferIndex,
        WindowFadeSteps, WindowFadeLevel,
        WindowFadeJitter, WindowFadeMode, operations);
}

static void RefreshHailstormTransition(
    GraphicsRefreshState *state,
    const GraphicsRefreshOperations *operations)
{
    ScreenFadeStartForHailstorm(state, operations);
    operations->presentGraphics(operations->userData);
    for (int32_t step = 0; step < HailstormFadeStepCount; ++step) {
        operations->screenFadeStep(operations->userData,
            state->screenFade, HailstormFadeBufferIndex);
        operations->presentGraphics(operations->userData);
    }
}

void GraphicsRefreshScreen(
    GraphicsRefreshState *state,
    const GraphicsRefreshOperations *operations,
    int32_t forceRefresh)
{
    if (state->skipRefresh == 1 ||
        (state->smackerVideoPlaying != 0 &&
            state->smackerUsesFrontSurface != 0)) {
        return;
    }

    if (state->currentWindowId != HailstormWindowId &&
        state->hailstormCountdown > 0 &&
        state->hailstormCountdown % HailstormRefreshPeriod == 0) {
        RefreshHailstormTransition(state, operations);
        return;
    }

    {
        const uint32_t accumulatedBits =
            (uint32_t)state->refreshAccumulatedMs +
            GraphicsMillisSinceLast(state, operations);
        memcpy(&state->refreshAccumulatedMs, &accumulatedBits,
            sizeof(accumulatedBits));
    }
    if (forceRefresh == 1) {
        state->refreshAccumulatedMs = GraphicsRefreshIntervalMs;
    }

    if (state->forceRefresh == 0 &&
        state->refreshAccumulatedMs < GraphicsRefreshIntervalMs) {
        return;
    }

    state->refreshAccumulatedMs = 0;
    state->forceRefresh = 0;
    if (state->currentWindowId != HailstormWindowId &&
        state->hailstormCountdown > 0 &&
        WindowDrawsSidebarBackground(state->currentWindowId) != 0) {
        operations->drawSidebarBackground(operations->userData);
        ScreenFadeStartForWindow(state, operations);
    }
    operations->presentGraphics(operations->userData);
}
