#pragma once
#include "walker/RecordQueries.h"

typedef struct CaravanDonkeyLive {
    void *userData;
    int32_t (*caravanLeader)(void *, int32_t walker); /* 0x00492360 */
    void (*follow)(void *, int32_t walker, int32_t leader, int32_t steps); /* 0x004B22E0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *walkImage; /* 0x00F55E8C */
    const int32_t *corpseImage; /* 0x00F55E94 */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} CaravanDonkeyLive;
void WalkerCaravanDonkeyActionLive(const CaravanDonkeyLive *c); /* 0x004923A0 */
