#include "runtime/AnimationFrameState.h"

static int32_t TickAtOrAfter(uint32_t currentTick, uint32_t deadline)
{
    const uint32_t signBit = UINT32_C(0x80000000);
    const uint32_t signDifference = (currentTick ^ deadline) & signBit;

    if (signDifference != 0) {
        return (deadline & signBit) != 0;
    }
    return currentTick >= deadline;
}

void AnimationFrameStateUpdate(
    AnimationFrameState *state, uint32_t currentTick)
{
    for (uint32_t slot = 0;
         slot < AnimationFrameSlotCount; ++slot) {
        state->updateDue[slot] = 0;
    }

    for (uint32_t slot = 0;
         slot < AnimationFrameSlotCount; ++slot) {
        const uint32_t stagger =
            slot * AnimationFrameStaggerTicks;
        const uint32_t deadline = state->lastUpdateTick[slot] + stagger;

        if (TickAtOrAfter(currentTick, deadline) != 0) {
            state->updateDue[slot] = 1;
            state->lastUpdateTick[slot] = currentTick;
        }
    }
}
