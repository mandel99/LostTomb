#pragma once

#include <stdint.h>

#include "walker/ProjectilePath.h"

typedef struct WalkerTargetSearchContext {
    const WalkerRecord *walkers;   /* 0x00BCD5F8 */
    const ProjectilePathContext *path;  /* 0x004B4420 */
    int32_t *nearestDistance;                 /* 0x00BCD5EC */
    int32_t *distanceX, *distanceY;          /* 0x00D3B4FC/0x00D3B4F8 */
    int32_t *resultX, *resultY;              /* 0x00D3B4E4/0x00D3B4E0 */
} WalkerTargetSearchContext;

/* Complete typed C translation of Pharaoh.exe 0x004BCD90: nearest active walker
   of type 0x5D (action other than 4) closer than `maxDistance` with a clear
   projectile path from (x, y); its tile goes to resultX/resultY. */
int32_t WalkerFindNearestEnemyWarshipInRange(const WalkerTargetSearchContext *c,
    int32_t x, int32_t y, int32_t maxDistance);
