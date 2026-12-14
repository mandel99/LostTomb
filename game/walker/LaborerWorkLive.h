#pragma once
#include "building/TypeQueries.h"
#include <stddef.h>
typedef uint8_t (*LaborerWorkCheck)(void *,int32_t,int32_t,uint8_t);
typedef struct LaborerWorkOperations {
    void *userData;
    uint8_t (*isFarm)(void *,int32_t); /* 0x00488030 */
    uint8_t (*activeOccupant)(void *,int32_t); /* 0x004894A0 */
    uint32_t (*resourcePermitted)(void *,int32_t); /* 0x00459240 */
    int32_t (*roadAccess)(void *,int32_t,int32_t,int32_t); /* 0x00480180 */
    int32_t (*routeExists)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x00519840 */
    int32_t (*roadNearby)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    int32_t (*waitingMason)(void *,int32_t,uint8_t); /* 0x004F29E0 */
    uint8_t (*levelTile)(void *,int32_t,int32_t *,int32_t *,uint8_t); /* 0x004F3370 */
    uint8_t (*pendingPiece)(void *,int32_t); /* 0x004EFD90 */
    int32_t (*storageSource)(void *,int32_t,int32_t,int8_t); /* 0x0045BB50 */
    int32_t (*pyramidTarget)(void *,int32_t,int32_t); /* 0x004F3000 */
    void (*detachSlot)(void *,int32_t); /* 0x004B3250 */
    LaborerWorkCheck sunTemple; /* 0x005421D0 */
    LaborerWorkCheck caesareum; /* 0x004176A0, this=006FD368 */
    LaborerWorkCheck lighthouse; /* 0x004E6C10, this=006DE548 */
    LaborerWorkCheck library; /* 0x0040ED70, this=006FD5D8 */
    LaborerWorkCheck mausoleum; /* 0x004E05F0 */
    LaborerWorkCheck smallRoyalTomb; /* 0x00559110, this=006F9320 */
    LaborerWorkCheck mediumRoyalTomb; /* 0x00559110, this=006F5648 */
    LaborerWorkCheck largeRoyalTomb; /* 0x00559110, this=006DE9E0 */
    LaborerWorkCheck grandRoyalTomb; /* 0x00559110, this=006E9188 */
} LaborerWorkOperations;
typedef struct LaborerWorkLive {
    const int32_t *floodState; /* 0x00D386D4 */ /* native this 0x00D05720 + 0x32FB4 */
    const int32_t *highestBuilding; /* 0x0078D790 */
    const int32_t *locustCountdown; /* 0x0078D79C */
    const int32_t *pyramidStyle; /* 0x005E4EF4 */
    const int32_t *pyramidParts; /* 0x0056F7D8 */
    const int32_t *mastabaParts; /* 0x0056F7EC */
    int32_t *candidateCount; /* 0x0078D7F0 */
    int32_t *candidateCursor; /* 0x0078D7F4 */
    int16_t *candidateIds; /* 0x0078D9A8 */ /* 500 words */
    int32_t *distanceDx; /* 0x00D3B4FC */
    int32_t *distanceDy; /* 0x00D3B4F8 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int16_t *buildingGrid; /* 0x00B4E6FC */
    BuildingRecord *buildings; /* 0x007999D8 */
    WalkerRecord *walkers; /* 0x00BCD5F8 */
    const LaborerWorkOperations *ops;
} LaborerWorkLive;
void LaborerFindWorkLive(const LaborerWorkLive *c,int32_t walkerId); /* 0x004BEEB0 */
