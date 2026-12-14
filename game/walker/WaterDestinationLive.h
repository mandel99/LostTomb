#pragma once
#include "walker/RecordQueries.h"
#include "runtime/RandomGenerator.h"
#include "map/TerrainQueries.h"
typedef struct DirectionPair32 {int32_t x,y;} DirectionPair32;
typedef struct WaterDestinationLive {
    WalkerQueryRecord *walkers;
    RandomGeneratorContext random;
    const uint32_t *terrain;
    const int32_t *directions; /* 0x005E4E0C, eight entries */
    const DirectionPair32 *coordinates; /* 0x005E4E30, eight pairs; native reads low WORD */
    const MapRingActorSearchContext *search;
    void *user;
    uint32_t (*otherDestination)(void *,int32_t); /* 0x004EC990, full EAX */
} WaterDestinationLive;
uint32_t WalkerWaterDestinationLive(const WaterDestinationLive *,int32_t,uint32_t); /*004EC4A0*/
