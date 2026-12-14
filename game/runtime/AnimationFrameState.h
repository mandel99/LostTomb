#pragma once

#include <stddef.h>
#include <stdint.h>

enum {
    AnimationFrameSlotCount = 51,
    AnimationFrameStaggerTicks = 20
};

typedef struct AnimationFrameState {
    uint32_t lastUpdateTick[AnimationFrameSlotCount]; /* 0x00605A6C */
    uint8_t updateDue[AnimationFrameSlotCount]; /* 0x00605B38 */
} AnimationFrameState;

_Static_assert(offsetof(AnimationFrameState, updateDue) == 204,
               "native animation timestamp array extent");
_Static_assert(offsetof(AnimationFrameState, updateDue) +
               sizeof(((AnimationFrameState *)0)->updateDue) == 255,
               "native animation update-flag array extent");

/* Original entry 0x0040F270. Updates the 51 staggered animation slots using
   the native signed 32-bit deadline comparison. */
void AnimationFrameStateUpdate(
    AnimationFrameState *state, uint32_t currentTick);
