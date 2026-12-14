#pragma once
#include "walker/RecordQueries.h"

typedef struct SledPullerLive {
    void *userData;
    int32_t (*sledOfPuller)(void *,int32_t,int32_t *); /* 0x004A34F0 */
    void (*followClosely)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004B23C0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    const int32_t *pullImage; /* 0x00F560B4 */
    const int32_t *walkImage; /* 0x00F560BC */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} SledPullerLive;
void WalkerSledPullerActionLive(const SledPullerLive *c); /* 0x004AF2C0 */
