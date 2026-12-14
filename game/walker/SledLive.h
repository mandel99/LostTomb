#pragma once
#include "walker/RecordQueries.h"

typedef struct SledLive {
    void *userData;
    int32_t (*sledOfPuller)(void *,int32_t,int32_t *); /* 0x004A34F0 */
    void (*followClosely)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004B23C0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    const int32_t *imageGroups; /* 0x00F55BB4, 8-byte entries */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} SledLive;
void WalkerSledActionLive(const SledLive *c); /* 0x004AB980 */
