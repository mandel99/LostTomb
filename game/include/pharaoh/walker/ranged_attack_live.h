#ifndef PHARAOH_RANGED_ATTACK_LIVE_H
#define PHARAOH_RANGED_ATTACK_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/walker/projectile_create.h"
typedef struct PharaohRangedAttackLive {
    PharaohWalkerQueryRecord *walkers;
    const PharaohWalkerTypeProperties *properties; /* 0x007090CC, stride 0x38 */
    const int32_t *target_x;        /* 0x00D3B4E4 */
    const int32_t *target_y;        /* 0x00D3B4E0 */
    PharaohProjectileCreateContext *projectiles;
    int32_t (*find_target)(int32_t,int32_t); /* 004BCF40 */
    void (*divide_fault)(void); /* nonreturning */
} PharaohRangedAttackLive;
void pharaoh_walker_ranged_attack_live(const PharaohRangedAttackLive *,int32_t); /* 0x004AED10 */
#endif
