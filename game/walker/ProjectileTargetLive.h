#pragma once
#include "military/ArmyUpdate.h"
#include "walker/ProjectilePath.h"
#include "scenario/PlayerRecord.h"
typedef struct ProjectileTargetLive {
    const WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    int32_t *distanceLimit; /* 0x00BCD5EC */
    int32_t *distanceDx; /* 0x00D3B4FC */
    int32_t *distanceDy; /* 0x00D3B4F8 */
    int32_t *resultX; /* 0x00D3B4E4 */
    int32_t *resultY; /* 0x00D3B4E0 */
    const ProjectilePathContext *path;
} ProjectileTargetLive;
/* 0x00499E50 */
int32_t WalkerSelectProjectileTarget(const ProjectileTargetLive *c,
    int32_t walkerId, int32_t maximumDistance);
