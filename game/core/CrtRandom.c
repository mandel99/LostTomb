#include "core/CrtRandom.h"

void CrtRandomSeed(CrtRandom *random, uint32_t seed)
{
    random->seed = seed;
}

uint32_t CrtRandomNext(CrtRandom *random)
{
    random->seed = random->seed * UINT32_C(214013) + UINT32_C(2531011);
    return (random->seed >> 16) & UINT32_C(0x7fff);
}
