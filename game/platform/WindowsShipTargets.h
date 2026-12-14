#pragma once
#include <stdint.h>
#include "walker/ProjectilePath.h"

/* Host adapter for Pharaoh.exe 0x004BCD60 (the nearest walker of type 0x5D
   from a walker). It lives in its own unit because its context type shares a
   name with the ring target search context of the simulation host. */
int32_t WindowsShipNearestEnemy(const WalkerQueryRecord *walkers,
    const ProjectilePathContext *path, int32_t *nearestDistance, int32_t *distanceX,
    int32_t *distanceY, int32_t *resultX, int32_t *resultY, int32_t walker,
    int32_t maxDistance);
