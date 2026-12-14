#pragma once
#include "walker/RecordQueries.h"
#include "map/RouteTargetsAndPaths.h"
typedef struct HerdTargetContext {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *mapOrigin; /* 0x00BCA2D8 */
    int16_t *slotWalkers;
    const AnimalRoutingContext *routing;
} HerdTargetContext;
int32_t HerdFindReachableTarget(const HerdTargetContext *c,int32_t x,int32_t y,int32_t maximumLength); /* 0x004A2320 */
