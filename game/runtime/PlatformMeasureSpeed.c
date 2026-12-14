#include "runtime/PlatformMeasureSpeed.h"

enum {
    DisplayModeFirst = 1,
    DisplayModeSecond = 2,
    DisplayModeThird = 3,
    PlatformMeasurementIterations = 3
};

static int32_t HasNativeIdleActionMode(int32_t displayMode)
{
    switch (displayMode) {
    case DisplayModeFirst:
    case DisplayModeSecond:
    case DisplayModeThird:
        return 1;
    default:
        return 0;
    }
}

void PlatformMeasureSpeed(
    PlatformMeasurementState *state,
    const PlatformMeasurementOperations *operations)
{
    const uint32_t firstStart = operations->timeGetTime(
        operations->userData);
    uint32_t firstEnd;
    uint32_t refreshStart;
    uint32_t refreshEnd;

    if (HasNativeIdleActionMode(state->displayMode) != 0) {
        for (uint32_t iteration = 0;
            iteration < PlatformMeasurementIterations;
            ++iteration) {
            ActorWalkingNoOperation();
        }
    }

    firstEnd = operations->timeGetTime(operations->userData);
    state->idleActionElapsedMs = firstEnd - firstStart;
    refreshStart = operations->timeGetTime(operations->userData);

    for (uint32_t iteration = 0;
        iteration < PlatformMeasurementIterations;
        ++iteration) {
        GraphicsRefreshScreen(operations->graphicsState,
            operations->graphicsOperations, 1);
    }

    refreshEnd = operations->timeGetTime(operations->userData);
    state->graphicsRefreshElapsedMs = refreshEnd - refreshStart;
    state->combinedElapsedMs = state->graphicsRefreshElapsedMs +
        state->idleActionElapsedMs;
}
