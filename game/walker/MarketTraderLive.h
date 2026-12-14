#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"

typedef struct MarketTraderLive {
    void *userData;
    int32_t (*foodStock)(void *, int32_t building); /* 0x004578B0 */
    int32_t (*goodsStock)(void *, int32_t building); /* 0x004579D0 */
    void (*roam)(void *); /* 0x00493610, its pushed argument is unused */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *walkImage; /* 0x00F55D7C */
    const int32_t *corpseImage; /* 0x00F55D84 */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} MarketTraderLive;
void WalkerMarketTraderActionLive(const MarketTraderLive *c); /* 0x00493EC0 */
