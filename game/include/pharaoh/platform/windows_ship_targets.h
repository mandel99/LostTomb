#ifndef PHARAOH_PLATFORM_WINDOWS_SHIP_TARGETS_H
#define PHARAOH_PLATFORM_WINDOWS_SHIP_TARGETS_H
#include <stdint.h>
#include "pharaoh/walker/projectile_path.h"

/* Host adapter for Pharaoh.exe 0x004BCD60 (the nearest walker of type 0x5D
   from a walker). It lives in its own unit because its context type shares a
   name with the ring target search context of the simulation host. */
int32_t pharaoh_windows_ship_nearest_enemy(const PharaohWalkerQueryRecord *walkers,
    const PharaohProjectilePathContext *path, int32_t *nearest_distance, int32_t *distance_x,
    int32_t *distance_y, int32_t *result_x, int32_t *result_y, int32_t walker,
    int32_t max_distance);

#endif
