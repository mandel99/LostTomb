#ifndef PHARAOH_PROJECTILE_TARGET_LIVE_H
#define PHARAOH_PROJECTILE_TARGET_LIVE_H
#include "pharaoh/military/army_update.h"
#include "pharaoh/walker/projectile_path.h"
typedef struct PharaohProjectileTargetLive {
    const PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const PharaohArmyPlayer *players; /* 0x00EA1870 */
    const int32_t *current_player; /* 0x00EAAC28 */
    int32_t *distance_limit; /* 0x00BCD5EC */
    int32_t *distance_dx; /* 0x00D3B4FC */
    int32_t *distance_dy; /* 0x00D3B4F8 */
    int32_t *result_x; /* 0x00D3B4E4 */
    int32_t *result_y; /* 0x00D3B4E0 */
    const PharaohProjectilePathContext *path;
} PharaohProjectileTargetLive;
/* 0x00499E50 */
int32_t pharaoh_walker_select_projectile_target(const PharaohProjectileTargetLive *c,
    int32_t walker_id, int32_t maximum_distance);
#endif
