#include "runtime/GameTickGate.h"

static int64_t SignedDwordValue(uint32_t bits)
{
    if ((bits & UINT32_C(0x80000000)) != 0) {
        return (int64_t)bits - INT64_C(0x100000000);
    }
    return bits;
}

static int32_t SignedDwordAtLeast(uint32_t left, uint32_t right)
{
    return SignedDwordValue(left) >= SignedDwordValue(right);
}

int32_t GameTickGatePoll(
    GameTickGateState *state,
    const GameTickGateOperations *operations)
{
    const uint32_t currentTick = operations->timeGetTime(
        operations->userData);
    const uint32_t elapsedBits = currentTick - state->lastReadyTick;
    uint32_t elapsedTicks = elapsedBits;
    const uint32_t speedDeltaBits =
        UINT32_C(100) - (uint32_t)state->gameSpeed;
    const int64_t signedSpeedDelta = SignedDwordValue(speedDeltaBits);
    int32_t speedIndex = (int32_t)(signedSpeedDelta / 10);

    if ((elapsedBits & UINT32_C(0x80000000)) != 0) {
        elapsedTicks = GameTickReadyInterval;
    }

    if (speedIndex >= GameTickSpeedLevelCount ||
        state->nativeTickPauseFlag != 0) {
        return 0;
    }

    const uint8_t windowId = state->activeWindowId;
    if (windowId == GameTickSpecialWindowA ||
        windowId == GameTickSpecialWindowB) {
        if (state->specialWindowTickPermission != 1) {
            return 0;
        }
    } else if (state->windowTickSuppression[windowId] != 0) {
        return 0;
    }

    if (state->nativeTickBlockerA != 0 ||
        state->nativeTickBlockerB != 0) {
        return 0;
    }

    if (speedIndex < 0) {
        speedIndex = 0;
    }

    const uint32_t thresholdPlusPadding =
        (uint32_t)state->speedDelayTicks[speedIndex] +
        GameTickThresholdPadding;
    if (SignedDwordAtLeast(elapsedTicks, thresholdPlusPadding) == 0) {
        return 0;
    }

    state->lastReadyTick = currentTick;
    return GameTickReadyInterval;
}

int32_t CityScrollTickGatePoll(uint32_t *lastReadyTick,
    int32_t scrollSpeed, const GameTickGateOperations *operations)
{
    const uint32_t currentTick = operations->timeGetTime(
        operations->userData);
    const uint32_t elapsedBits = currentTick - *lastReadyTick;
    int64_t elapsed = SignedDwordValue(elapsedBits);
    const int32_t speedIndex = (int32_t)(SignedDwordValue(
        UINT32_C(100) - (uint32_t)scrollSpeed) / 10);
    const uint32_t threshold = (uint32_t)speedIndex * UINT32_C(12) + 2u;

    if (elapsed < 0) elapsed = 10000;
    if (speedIndex < 10 && elapsed >= SignedDwordValue(threshold)) {
        *lastReadyTick = currentTick;
        return 1;
    }
    return 0;
}
