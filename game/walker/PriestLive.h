#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"

typedef struct PriestLive {
    void *userData;
    void (*roam)(void *); /* 0x00493610, its pushed argument is unused */
    int32_t (*godIndex)(void *, int32_t building); /* 0x004C5120 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *imageGroups; /* 0x00F55BB4, 8-byte entries */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PriestLive;
void WalkerPriestActionLive(const PriestLive *c); /* 0x00494010 */
