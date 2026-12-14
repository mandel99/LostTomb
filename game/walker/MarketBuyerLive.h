#pragma once
#include <stdint.h>
#include "building/TypeQueries.h"
#include "walker/RecordQueries.h"

/* Live context of the bazaar buyer walker action, type 39. */
typedef struct MarketBuyerLive {
    void *userData;
    void (*melee)(void *, int32_t);                                        /* 0x004B17D0 */
    void (*corpseTick)(void *, int32_t);                                  /* 0x004B1D50 */
    void (*move)(void *, int32_t, int32_t);                                /* 0x004A5DA0 */
    void (*detachSlot)(void *, int32_t);                                  /* 0x004B3250 */
    uint8_t (*queuedForFerry)(void *, int32_t);                          /* 0x004A35E0 */
    void (*shop)(void *, int32_t walker, int32_t bazaar, int32_t source);  /* 0x00496060 */
    const int32_t *currentWalker;     /* 0x00D056F8 */
    const int32_t *orientation;        /* 0x00BCA2E0 */
    int32_t *imageDirection;          /* 0x00E94E00 */
    const int32_t (*imageGroups)[2];  /* 0x00F55BB4, stride 8 */
    const uint8_t *corpseOffsets;     /* 0x005D048C */
    const int32_t *walkerTypeStats;  /* 0x007090D0, 56-byte entries */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers;          /* 0x00BCD5F8 */
} MarketBuyerLive;

void WalkerMarketBuyerActionLive(const MarketBuyerLive *c); /* 0x00496140 */
