#ifndef PHARAOH_RUNTIME_PLATFORM_MEASURE_SPEED_H
#define PHARAOH_RUNTIME_PLATFORM_MEASURE_SPEED_H

#include "pharaoh/runtime/graphics_refresh.h"

#include <stdint.h>

typedef struct PharaohPlatformMeasurementState {
    int32_t display_mode;                 /* 0x00E38E68 */
    uint32_t idle_action_elapsed_ms;      /* 0x00E390FC */
    uint32_t graphics_refresh_elapsed_ms; /* 0x00E390F4 */
    uint32_t combined_elapsed_ms;         /* 0x00E39104 */
} PharaohPlatformMeasurementState;

typedef struct PharaohPlatformMeasurementOperations {
    void *user_data;
    uint32_t (*time_get_time)(void *user_data); /* IAT 0x0056F22C */
    PharaohGraphicsRefreshState *graphics_state;
    const PharaohGraphicsRefreshOperations *graphics_operations;
} PharaohPlatformMeasurementOperations;

/* Original entry 0x004CF8E0. The 0x004D0280 graphics-refresh routine remains
   a typed operation endpoint while its own stateful body is not yet ported. */
void pharaoh_platform_measure_speed(
    PharaohPlatformMeasurementState *state,
    const PharaohPlatformMeasurementOperations *operations);

/* Original entry 0x0051F780 ActorWalkingNoOperation. */
void pharaoh_actor_walking_no_operation(void);

#endif
