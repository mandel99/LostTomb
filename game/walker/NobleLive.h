#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"

typedef struct NobleLive {
    void *userData;
    void (*roam)(void *); /* 0x00493610, its pushed argument is unused */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *walkImage; /* 0x00F56324 */
    const int32_t *corpseImage; /* 0x00F5632C */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} NobleLive;
void WalkerNobleActionLive(const NobleLive *c); /* 0x00496F20 */
