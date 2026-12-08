#include "pharaoh/platform/windows_ship_targets.h"
#include "pharaoh/walker/target_from_walker.h"

int32_t pharaoh_windows_ship_nearest_enemy(const PharaohWalkerQueryRecord *walkers,
    const PharaohProjectilePathContext *path, int32_t *nearest_distance, int32_t *distance_x,
    int32_t *distance_y, int32_t *result_x, int32_t *result_y, int32_t walker,
    int32_t max_distance)
{
    const PharaohWalkerTargetSearchContext c = {.walkers = walkers, .path = path,
        .nearest_distance = nearest_distance, .distance_x = distance_x,
        .distance_y = distance_y, .result_x = result_x, .result_y = result_y};
    return pharaoh_walker_find_nearest_type_5d_from_walker(&c, walker, max_distance); /* 0x004BCD60 */
}
