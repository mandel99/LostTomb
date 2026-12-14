#include "runtime/RandomGenerator.h"

#include <stddef.h>

_Static_assert(sizeof(RandomGeneratorValues) == 0x24 &&
    offsetof(RandomGeneratorValues, random1_7Bit) == 0x10 &&
    offsetof(RandomGeneratorValues, seed2) == 0x1c &&
    offsetof(RandomGeneratorValues, seed1) == 0x20,
    "Native random generator value layout");

enum {
    RandomFeedbackShift = 4,
    RandomFeedbackTopBit = 0x40000000,
    RandomShiftsPerAdvance = 31,
    Random3BitMask = 7,
    Random7BitMask = 0x7f,
    Random15BitMask = 0x7fff
};

void RandomGeneratorAdvance(
    const RandomGeneratorContext *context)
{
    RandomGeneratorValues *const values = context->values;
    context->pool[*context->poolIndex] = values->random1_7Bit;
    ++*context->poolIndex;
    if (*context->poolIndex >= RandomPoolLength) {
        *context->poolIndex = 0;
    }

    for (int32_t shift = 0; shift < RandomShiftsPerAdvance; ++shift) {
        const uint32_t feedback1 =
            ((values->seed1 >> RandomFeedbackShift) ^ values->seed1) & 1;
        const uint32_t feedback2 =
            ((values->seed2 >> RandomFeedbackShift) ^ values->seed2) & 1;
        values->seed1 >>= 1;
        values->seed2 >>= 1;
        if (feedback1 != 0) {
            values->seed1 |= RandomFeedbackTopBit;
        }
        if (feedback2 != 0) {
            values->seed2 |= RandomFeedbackTopBit;
        }
    }

    values->random1_15Bit = values->seed1 & Random15BitMask;
    values->random1_7Bit = values->seed1 & Random7BitMask;
    values->random1_3Bit = values->seed1 & Random3BitMask;
    values->random2_15Bit = values->seed2 & Random15BitMask;
    values->random2_7Bit = values->seed2 & Random7BitMask;
    values->random2_3Bit = values->seed2 & Random3BitMask;
}

void RandomGeneratorFillPool(
    const RandomGeneratorContext *context)
{
    *context->poolIndex = 0;
    for (int32_t item = 0; item < RandomPoolLength; ++item) {
        RandomGeneratorAdvance(context);
    }
}

/* Complete full-EAX translation of Pharaoh.exe 0x0042FBB0. */
uint32_t RandomGeneratorRollDisease(
    const RandomGeneratorContext *context, int32_t healthRating)
{
    uint32_t quotient;
    uint32_t remainder;
    RandomGeneratorAdvance(context);
    quotient = context->values->random1_15Bit / 100u;
    remainder = context->values->random1_15Bit % 100u;
    return (quotient & 0xffffff00u) |
        (uint32_t)((int32_t)remainder < 40 - healthRating);
}

