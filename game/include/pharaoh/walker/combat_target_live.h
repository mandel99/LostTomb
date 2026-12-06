#ifndef PHARAOH_COMBAT_TARGET_LIVE_H
#define PHARAOH_COMBAT_TARGET_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/walker/projectile_path.h"
typedef struct PharaohCombatTargetContext {
    const PharaohWalkerQueryRecord *walkers;
    const int32_t *const *formation_target; /* one field view per formation: BCBA54 + ID*90 */
    const PharaohProjectilePathContext *projectile;
    int32_t *distance_limit,*distance_dx,*distance_dy,*result_x,*result_y;
} PharaohCombatTargetContext;
int32_t pharaoh_walker_combat_target_live(const PharaohCombatTargetContext *,int32_t,int32_t); /* 00499B50 */
#endif
