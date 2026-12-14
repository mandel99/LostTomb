#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"

/* Hunter walker (Pharaoh.exe 0x004A2430): searches for reachable game, closes in,
   shoots it, packs the carcass and carries 100 units back to its lodge. */
typedef struct HunterLive {
    void *userData;
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*findPrey)(void *,int32_t,int32_t,int32_t); /* 0x004A2320 */
    void (*removeRoute)(void *,int32_t); /* 0x004B3250 */
    void (*moveTicks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    int32_t (*targetDirection)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0051CD80 */
    void (*playSound)(void *,int32_t,int32_t,int32_t); /* 0x0053B4A0 */
    int32_t (*createProjectile)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B45C0 */
    int32_t (*queuedForFerry)(void *,int32_t); /* 0x004A35E0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const uint8_t *palette; /* 0x00784CB0 */
    int32_t *distanceX; /* 0x00D3B4FC */
    int32_t *distanceY; /* 0x00D3B4F8 */
    const int32_t *imageGroups; /* 0x00F55BB4, 8-byte entries */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} HunterLive;
void WalkerHunterActionLive(const HunterLive *c); /* 0x004A2430 */
