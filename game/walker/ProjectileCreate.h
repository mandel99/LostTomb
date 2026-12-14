#pragma once

#include "walker/Create.h"
#include "walker/Sound.h"
#include "runtime/CrtAsin.h"

typedef struct ProjectileCreateContext {
    WalkerCreateContext *walkerCreate;
    const WalkerSoundContext *sound;
    const CrtMathEnvironment *math;
    const volatile int32_t *currentPlayer; /* native DWORD 0x00EAAC28 */
} ProjectileCreateContext;

/* Native004B45C0. All contexts bind the actual shared walker and process state. */
int32_t WalkerProjectileCreate(ProjectileCreateContext *context,
    int32_t owner,int32_t x,int32_t y,int32_t targetX,int32_t targetY,int32_t kind);
