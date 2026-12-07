#ifndef PHARAOH_COMBAT_TARGET_LIVE_H
#define PHARAOH_COMBAT_TARGET_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/walker/projectile_path.h"
#include "pharaoh/military/army_update.h"
typedef struct PharaohCombatTargetContext {
    const PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const PharaohArmyFormation *formations; /* 0x00BCB9C8 */
    const PharaohProjectilePathContext *projectile;
    int32_t *distance_limit; /* 0x00BCD5EC */
    int32_t *distance_dx; /* 0x00D3B4FC */
    int32_t *distance_dy; /* 0x00D3B4F8 */
    int32_t *result_x; /* 0x00D3B4E4 */
    int32_t *result_y; /* 0x00D3B4E0 */
} PharaohCombatTargetContext;
int32_t pharaoh_walker_combat_target_live(const PharaohCombatTargetContext *,int32_t,int32_t); /* 00499B50 */
#endif
