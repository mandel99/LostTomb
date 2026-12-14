#pragma once
#include "walker/RecordQueries.h"
#include "walker/ProjectileCreate.h"
typedef struct RangedAttackLive {
    WalkerQueryRecord *walkers;
    const WalkerTypeProperties *properties; /* 0x007090CC, stride 0x38 */
    const int32_t *targetX;        /* 0x00D3B4E4 */
    const int32_t *targetY;        /* 0x00D3B4E0 */
    ProjectileCreateContext *projectiles;
    int32_t (*findTarget)(int32_t,int32_t); /* 004BCF40 */
    void (*divideFault)(void); /* nonreturning */
} RangedAttackLive;
void WalkerRangedAttackLive(const RangedAttackLive *,int32_t); /* 0x004AED10 */
