#include "runtime/AnimationTickCounters.h"

static void AdvanceCounter(int32_t *counter, int32_t period)
{
    const uint32_t nextBits = (uint32_t)*counter + UINT32_C(1);
    *counter = (int32_t)nextBits;
    if ((int32_t)nextBits >= period) {
        *counter = 0;
    }
}

void AnimationTickCountersAdvance(
    AnimationTickCounters *counters)
{
    AdvanceCounter(&counters->every4Ticks, 4);
    AdvanceCounter(&counters->every8Ticks, 8);
    AdvanceCounter(&counters->every16Ticks, 16);
    AdvanceCounter(&counters->every24Ticks, 24);
    AdvanceCounter(&counters->every32Ticks, 32);
    AdvanceCounter(&counters->every64Ticks, 64);
    AdvanceCounter(&counters->every128Ticks, 128);
    AdvanceCounter(&counters->every256Ticks, 256);
    AdvanceCounter(&counters->every384Ticks, 384);
    AdvanceCounter(&counters->every768Ticks, 768);
}
