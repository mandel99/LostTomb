#pragma once

#include <stdint.h>

enum { RandomPoolLength = 100 };

typedef struct RandomGeneratorValues {
    uint32_t random2_15Bit;
    uint32_t random2_7Bit;
    uint32_t random2_3Bit;
    uint32_t random1_15Bit;
    uint32_t random1_7Bit;
    uint32_t random1_3Bit;
    uint32_t seed3;
    uint32_t seed2;
    uint32_t seed1;
} RandomGeneratorValues;

typedef struct RandomGeneratorContext {
    RandomGeneratorValues *values;    /* 0x00D3B364, seeds at +0x1C/+0x20 */
    uint32_t *pool;                          /* 0x00D3B1C8, 100 DWORDs */
    int32_t *poolIndex;                     /* 0x00D3B1C4 */
} RandomGeneratorContext;

/* One generator advance is inlined in native 0x004D7090. */
void RandomGeneratorAdvance(
    const RandomGeneratorContext *context);
/* Native entry 0x004CDD60. */
void RandomGeneratorFillPool(
    const RandomGeneratorContext *context);
uint32_t RandomGeneratorRollDisease(
    const RandomGeneratorContext *context, int32_t healthRating);
