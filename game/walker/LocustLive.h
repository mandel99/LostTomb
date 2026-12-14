#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"
#include "runtime/RandomGenerator.h"

/* Locust swarm walker (Pharaoh.exe 0x004B03B0, type 107): routes to its
   target farm, eats its progress while the locust countdown lasts and then
   flies off toward the far side of the map. */
typedef struct LocustLive {
    void *userData;
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    void (*routeStart)(void *,int32_t); /* 0x004B2D20 */
    void (*move)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*detachSlot)(void *,int32_t); /* 0x004B3250 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *locustCountdown; /* 0x0078D79C */
    const int32_t *mapWidth; /* 0x00BCA2D0 */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    const int32_t (*imageGroups)[2]; /* 0x00F55BB4, stride 8 */
    RandomGeneratorContext random; /* 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} LocustLive;
void WalkerLocustActionLive(const LocustLive *c); /* 0x004B03B0 */
