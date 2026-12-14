#pragma once
#include "walker/RecordQueries.h"
#include "map/TerrainQueries.h"
#include "runtime/RandomGenerator.h"
#include "core/CrtRandom.h"
typedef struct WalkerTargetLive {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const WalkerTypeProperties *properties; /* 0x007090CC */
    const volatile int32_t *enabled; /* 0x00D0563C */
    const volatile int32_t *distance; /* 0x00BCD5EC */
    void *user;
    int32_t (*findTarget)(void *,int32_t,int32_t); /* 0x00499B50 */
} WalkerTargetLive;
int32_t WalkerCheckTargetLive(const WalkerTargetLive *,int32_t); /* 00497CF0 */
typedef struct HerdActionLive {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    int16_t *slotWalkers;
    const MapRingActorSearchContext *search;
    const uint32_t *approachKinds; /* 0x005E4DF0, 3 */
    const uint32_t *herdKinds; /* 0x005E4DD0, 4 */
    int32_t *searchResultY; /* [scratch] only the stubbed ring search receives it */
    RandomGeneratorContext random; /* values D3B364, pool D3B1C8, index D3B1C4 */
    CrtRandom *crtRandom; /* 0x00604950 */
    void *user;
    uint32_t (*milliseconds)(void *); /* timeGetTime, IAT 0x0056F22C */
    uint8_t (*findMeetingTile)(void *,int32_t,int32_t,int32_t,int32_t,int16_t *,int16_t *); /* 0x004EABF0 */
} HerdActionLive;
/* Native writes AL only; upper EAX requires a native ABI adapter if consumed. */
uint8_t WalkerHerdActionLive(const HerdActionLive *,int32_t); /* 004EB000 */
