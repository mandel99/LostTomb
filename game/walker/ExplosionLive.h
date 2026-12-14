#pragma once
#include "walker/RecordQueries.h"

/* Walker type 6: the dust cloud of a collapse or fire. A large cloud
   (field +0x15C set) plays sprite group 589 for 20 frames at one or two
   ticks a frame by walker parity; a small one plays group 582 for 15
   frames at three ticks a frame. It drifts cross country and dies when the
   animation ends. */
typedef struct ExplosionLive {
    void *userData;
    int32_t (*moveCrossCountry)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *imageGroups; /* 0x00F55BB4, 8-byte entries */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} ExplosionLive;

void WalkerExplosionActionLive(const ExplosionLive *c); /* 0x0048C200 */
