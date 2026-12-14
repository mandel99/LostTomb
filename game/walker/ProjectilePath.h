#pragma once

#include "walker/RecordQueries.h"

/* Native004B4180/43A0/43E0 logical WORD effects; no incidental GPR API. */
void WalkerCrossCountryUpdateError(volatile WalkerRecord *walker);
void WalkerCrossCountryStepY(volatile WalkerRecord *walker);
void WalkerCrossCountryStepX(volatile WalkerRecord *walker);

typedef struct ProjectilePathContext {
    WalkerRecord *walkers;              /* 0x00BCD5F8 */
    const uint32_t *terrain;                        /* 0x00AF598C */
    const uint8_t *bitfields;                       /* 0x00B285CC */
    const volatile int32_t *tileGridBaseOffset;  /* 0x00BCA2D8 */
} ProjectilePathContext;

/* Native004B4420 modifies the real scratch walker0, even on failure. */
uint32_t WalkerProjectilePathClear(const ProjectilePathContext *context,
    int32_t x,int32_t y,int32_t targetX,int32_t targetY);
/* Native004B46B0 full EAX is0/1; positive target ids retain unchecked indexing. */
uint32_t WalkerLinkedTargetValid(const WalkerRecord *walkers,
    int32_t walkerId);
