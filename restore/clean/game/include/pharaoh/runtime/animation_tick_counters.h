#ifndef PHARAOH_RUNTIME_ANIMATION_TICK_COUNTERS_H
#define PHARAOH_RUNTIME_ANIMATION_TICK_COUNTERS_H

#include <stdint.h>

/* Native 0x00D3B40C..0x00D3B430, the longest period first. */
typedef struct PharaohAnimationTickCounters {
    int32_t every_768_ticks; /* 0x00D3B40C */
    int32_t every_384_ticks; /* 0x00D3B410 */
    int32_t every_256_ticks; /* 0x00D3B414 */
    int32_t every_128_ticks; /* 0x00D3B418 */
    int32_t every_64_ticks; /* 0x00D3B41C */
    int32_t every_32_ticks; /* 0x00D3B420 */
    int32_t every_24_ticks; /* 0x00D3B424 */
    int32_t every_16_ticks; /* 0x00D3B428 */
    int32_t every_8_ticks; /* 0x00D3B42C */
    int32_t every_4_ticks; /* 0x00D3B430 */
} PharaohAnimationTickCounters;

/* Native entry 0x004CDC70. */
void pharaoh_animation_tick_counters_advance(
    PharaohAnimationTickCounters *counters);

#endif
