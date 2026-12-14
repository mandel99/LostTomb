#pragma once
#include "walker/RecordQueries.h"
typedef struct WalkerCombatResetContext {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const WalkerTypeProperties *properties; /* 0x007090CC */
} WalkerCombatResetContext;
void WalkerResetCombat(const WalkerCombatResetContext *c, int32_t walkerId); /* 0x00461F90 */
