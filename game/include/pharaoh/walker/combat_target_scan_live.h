#ifndef PHARAOH_WALKER_COMBAT_TARGET_SCAN_LIVE_H
#define PHARAOH_WALKER_COMBAT_TARGET_SCAN_LIVE_H
#include "pharaoh/runtime/native_leaf_queries.h"
#include "pharaoh/walker/projectile_path.h"

typedef struct PharaohCombatTargetScanContext {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8, 2000 records */
    const PharaohNativeLegionRecord *formations; /* 0x00BCB9C8, group-status owner view */
    const PharaohWalkerTypeProperties *properties; /* 0x007090CC */
    const volatile int32_t *current_walker_id; /* 0x00D056F8 */
    volatile int32_t *best_distance; /* 0x00BCD5EC */
    volatile int32_t *distance_x; /* 0x00D3B4FC */
    volatile int32_t *distance_y; /* 0x00D3B4F8 */
    volatile int32_t *result_y; /* 0x00D3B4E0 */
    volatile int32_t *result_x; /* 0x00D3B4E4 */
    const PharaohProjectilePathContext *projectile;
} PharaohCombatTargetScanContext;
int32_t pharaoh_walker_combat_target_at(const PharaohCombatTargetScanContext *c,
    int32_t x, int32_t y, int32_t initial_distance); /* 0x004BCF70 */
int32_t pharaoh_walker_combat_target_from_walker(const PharaohCombatTargetScanContext *c,
    int32_t walker_id, int32_t initial_distance); /* 0x004BCF40 */
#endif
