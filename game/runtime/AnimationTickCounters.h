#pragma once

#include <stdint.h>

/* Native 0x00D3B40C..0x00D3B430, the longest period first. */
typedef struct AnimationTickCounters {
    int32_t every768Ticks; /* 0x00D3B40C */
    int32_t every384Ticks; /* 0x00D3B410 */
    int32_t every256Ticks; /* 0x00D3B414 */
    int32_t every128Ticks; /* 0x00D3B418 */
    int32_t every64Ticks; /* 0x00D3B41C */
    int32_t every32Ticks; /* 0x00D3B420 */
    int32_t every24Ticks; /* 0x00D3B424 */
    int32_t every16Ticks; /* 0x00D3B428 */
    int32_t every8Ticks; /* 0x00D3B42C */
    int32_t every4Ticks; /* 0x00D3B430 */
} AnimationTickCounters;

/* Native entry 0x004CDC70. */
void AnimationTickCountersAdvance(
    AnimationTickCounters *counters);
