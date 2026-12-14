#pragma once
#include "map/TerrainQueries.h"
#include "core/CrtRandom.h"
typedef struct HunterRule {int32_t delay,radius;uint8_t reserved[40];} HunterRule;
typedef struct HunterTargetContext {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const int16_t *difficulty; /* 0x00784B94 */
    const uint32_t *mode; /* 0x00784CB0 */
    const HunterRule *rules; /* 0x005E4CD0 */
    CrtRandom *random; /* 0x00604950 */
    const MapRingActorSearchContext *search;
    MapRingTileCallback callback; /* 0x004EAE20 */
    void *user;
    uint32_t (*timeMs)(void *); /* timeGetTime, IAT 0x0056F22C */
} HunterTargetContext;
uint32_t WalkerHunterTargetLive(HunterTargetContext *c,int32_t id);
