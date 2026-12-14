#pragma once
#include "runtime/NativeLeafQueries.h"
#include "walker/ProjectilePath.h"
#include "military/FormationRecord.h"

typedef struct CombatTargetScanContext {
    WalkerRecord *walkers; /* 0x00BCD5F8, 2000 records */
    const FormationRecord *formations; /* 0x00BCB9C8, group-status owner view */
    const WalkerTypeProperties *properties; /* 0x007090CC */
    const volatile int32_t *currentWalkerId; /* 0x00D056F8 */
    volatile int32_t *bestDistance; /* 0x00BCD5EC */
    volatile int32_t *distanceX; /* 0x00D3B4FC */
    volatile int32_t *distanceY; /* 0x00D3B4F8 */
    volatile int32_t *resultY; /* 0x00D3B4E0 */
    volatile int32_t *resultX; /* 0x00D3B4E4 */
    const ProjectilePathContext *projectile;
} CombatTargetScanContext;
int32_t WalkerCombatTargetAt(const CombatTargetScanContext *c,
    int32_t x, int32_t y, int32_t initialDistance); /* 0x004BCF70 */
int32_t WalkerCombatTargetFromWalker(const CombatTargetScanContext *c,
    int32_t walkerId, int32_t initialDistance); /* 0x004BCF40 */
