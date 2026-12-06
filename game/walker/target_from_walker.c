#include "pharaoh/walker/target_from_walker.h"
/* 0x004BCD60 */
int32_t pharaoh_walker_find_nearest_type_5d_from_walker(const PharaohWalkerTargetSearchContext *c,
    int32_t walker_id, int32_t max_distance)
{
    const PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    return pharaoh_walker_find_nearest_type_5d_in_range(c, w->x, w->y, max_distance);
}
