#pragma once
#include "walker/RecordQueries.h"
#include "walker/ProjectilePath.h"
#include "military/ArmyUpdate.h"
#include "military/FormationRecord.h"
typedef struct CombatTargetContext {
    const WalkerRecord *walkers; /* 0x00BCD5F8 */
    const FormationRecord *formations; /* 0x00BCB9C8 */
    const ProjectilePathContext *projectile;
    int32_t *distanceLimit; /* 0x00BCD5EC */
    int32_t *distanceDx; /* 0x00D3B4FC */
    int32_t *distanceDy; /* 0x00D3B4F8 */
    int32_t *resultX; /* 0x00D3B4E4 */
    int32_t *resultY; /* 0x00D3B4E0 */
} CombatTargetContext;
int32_t WalkerCombatTargetLive(const CombatTargetContext *,int32_t,int32_t); /* 00499B50 */
