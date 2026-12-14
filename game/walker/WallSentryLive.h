#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"

/* Wall sentry walker (Pharaoh.exe 0x00497450, type 42): leaves its tower,
   patrols the walls and gatehouses around it and throws javelins at the
   targets in range; off the walls it dies. */
typedef struct WallSentryLive {
    void *userData;
    int32_t (*checkTarget)(void *,int32_t); /* 0x00497CF0 */
    void (*playSound)(void *,int32_t,int32_t,int32_t); /* 0x0053B4A0 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*findRoamTile)(void *,int32_t); /* 0x00497A30 */
    void (*move)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*detachFromTile)(void *,int32_t); /* 0x004B5420 */
    void (*attachToTile)(void *,int32_t); /* 0x004B52F0 */
    void (*detachSlot)(void *,int32_t); /* 0x004B3250 */
    void (*advanceTicks)(void *,int32_t,int32_t); /* 0x004B28A0 */
    int32_t (*findTarget)(void *,int32_t,int32_t); /* 0x00499B50 */
    int32_t (*targetDirection)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0051CD80 */
    int32_t (*createProjectile)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B45C0 */
    int32_t (*queuedForFerry)(void *,int32_t); /* 0x004A35E0, AL only */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    const int32_t *gridOrigin; /* 0x00BCA2D8 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const uint8_t *shotOffsets; /* 0x005D050C, 128 bytes */
    const int32_t (*imageGroups)[2]; /* 0x00F55BB4, stride 8 */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} WallSentryLive;
void WalkerWallSentryActionLive(const WallSentryLive *c); /* 0x00497450 */
