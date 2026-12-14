#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"

typedef struct ReedGathererLive {
    void *userData;
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    int32_t (*findReeds)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004867E0 */
    void (*detachTile)(void *,int32_t); /* 0x004B5420 */
    void (*moveTicks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*updateReedImage)(void *,int32_t); /* 0x00486600 */
    void (*removeRoute)(void *,int32_t); /* 0x004B3250 */
    uint8_t (*keepResting)(void *,int32_t); /* 0x004A35E0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *gatheringBlocked; /* 0x0078D7B0 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    const int32_t *gridBase; /* 0x00BCA2D8 */
    uint8_t *reedGrowth; /* 0x00A43EAC */
    const int16_t *walkerGrid; /* 0x00B350DC */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *walkImage; /* 0x00F55E14 */
    const int32_t *deathImage; /* 0x00F55E1C */
    const int32_t *workImage; /* 0x00F55E24 */
    const int32_t *carryImage; /* 0x00F55E2C */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} ReedGathererLive;
void WalkerReedGathererActionLive(const ReedGathererLive *c); /* 0x004AC9F0 */
