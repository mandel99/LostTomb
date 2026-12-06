#ifndef PHARAOH_WALKER_WALKER_TARGET_SEARCH_H
#define PHARAOH_WALKER_WALKER_TARGET_SEARCH_H

#include <stdint.h>

#include "pharaoh/walker/projectile_path.h"

typedef struct PharaohWalkerTargetSearchContext {
    const PharaohWalkerQueryRecord *walkers;   /* 0x00BCD5F8 */
    const PharaohProjectilePathContext *path;  /* 0x004B4420 */
    int32_t *nearest_distance;                 /* 0x00BCD5EC */
    int32_t *distance_x, *distance_y;          /* 0x00D3B4FC/0x00D3B4F8 */
    int32_t *result_x, *result_y;              /* 0x00D3B4E4/0x00D3B4E0 */
} PharaohWalkerTargetSearchContext;

/* Complete typed C translation of Pharaoh.exe 0x004BCD90: nearest active walker
   of type 0x5D (action other than 4) closer than `max_distance` with a clear
   projectile path from (x, y); its tile goes to result_x/result_y. */
int32_t pharaoh_walker_find_nearest_type_5d_in_range(const PharaohWalkerTargetSearchContext *c,
    int32_t x, int32_t y, int32_t max_distance);

#endif
