#pragma once

#include "runtime/GraphicsRefresh.h"

#include <stdint.h>

typedef struct PlatformMeasurementState {
    int32_t displayMode;                 /* 0x00E38E68 */
    uint32_t idleActionElapsedMs;      /* 0x00E390FC */
    uint32_t graphicsRefreshElapsedMs; /* 0x00E390F4 */
    uint32_t combinedElapsedMs;         /* 0x00E39104 */
} PlatformMeasurementState;

typedef struct PlatformMeasurementOperations {
    void *userData;
    uint32_t (*timeGetTime)(void *userData); /* IAT 0x0056F22C */
    GraphicsRefreshState *graphicsState;
    const GraphicsRefreshOperations *graphicsOperations;
} PlatformMeasurementOperations;

/* Original entry 0x004CF8E0. The 0x004D0280 graphics-refresh routine remains
   a typed operation endpoint while its own stateful body is not yet ported. */
void PlatformMeasureSpeed(
    PlatformMeasurementState *state,
    const PlatformMeasurementOperations *operations);

/* Original entry 0x0051F780 ActorWalkingNoOperation. */
void ActorWalkingNoOperation(void);
