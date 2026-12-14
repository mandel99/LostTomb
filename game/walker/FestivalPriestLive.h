#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"
#include "core/CrtRandom.h"

typedef struct FestivalPriestLive {
    void *userData;
    void (*moveTicks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*removeRoute)(void *,int32_t); /* 0x004B3250 */
    int32_t (*templeGod)(void *,int32_t); /* 0x004C5120 */
    CrtRandom *crtRandom; /* 0x00604950 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *festivalX; /* city 0x00EA6010 of the current player */
    const int32_t *festivalY; /* city 0x00EA6014 of the current player */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *imageGroups; /* 0x00F55BB4, 8-byte entries */
    const int32_t *walkerTypeSpeeds; /* 0x007090EC, 56-byte entries */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} FestivalPriestLive;
void WalkerFestivalPriestActionLive(const FestivalPriestLive *c); /* 0x004ACEB0 */
