#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"

/* Fishing boat walker (Pharaoh.exe 0x004937A0, type 25): claims a free
   wharf, sails to the nearest fishing point, fishes there and brings the
   catch back to the wharf. */
typedef struct FishingBoatLive {
    void *userData;
    int32_t (*findWharf)(void *,int32_t); /* 0x00480B80 */
    void (*waterTileNextTo)(void *,int32_t,int32_t,int32_t); /* 0x004806C0 */
    void (*detachSlot)(void *,int32_t); /* 0x004B3250 */
    void (*move)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    int32_t (*spaceBlocked)(void *,int32_t); /* 0x00480D60 */
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*scaleToPercent)(void *,int32_t,int32_t); /* 0x004CDE60 */
    int32_t (*findFishingPoint)(void *,int32_t); /* 0x00480C60 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    const int32_t *sweepCountdown; /* 0x0078D7B0 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    const int32_t *laborModels; /* 0x00705EB8, 40-byte entries, laborers first */
    const int32_t (*imageGroups)[2]; /* 0x00F55BB4, stride 8 */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} FishingBoatLive;
void WalkerFishingBoatActionLive(const FishingBoatLive *c); /* 0x004937A0 */
