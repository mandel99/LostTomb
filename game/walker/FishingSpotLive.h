#pragma once
#include "walker/RecordQueries.h"
#include "runtime/RandomGenerator.h"
#include "core/CrtRandom.h"

typedef struct FishingSpotLive {
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *spotImage; /* 0x00F56DFC */
    RandomGeneratorContext random; /* values 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    CrtRandom *crtRandom; /* 0x00604950 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} FishingSpotLive;
void WalkerFishingSpotActionLive(const FishingSpotLive *c); /* 0x004AF140 */
