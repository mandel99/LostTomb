#ifndef PHARAOH_WARSHIP_PATROL_LIVE_H
#define PHARAOH_WARSHIP_PATROL_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/walker/projectile_create.h"

typedef struct PharaohWarshipPatrolLive {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const PharaohWalkerTypeProperties *properties; /* 0x007090CC */
    PharaohProjectileCreateContext *projectiles;
    int16_t *slot_walkers;
    int32_t *distance_dx, *distance_dy; /* 0x00D3B4FC, 0x00D3B4F8 */
    int32_t *enemy_x, *enemy_y, *enemy_best_distance; /* 0x00D3B4E4, 0x00D3B4E0, 0x00BCD5EC */
    void *user_data;
    void (*move_ship)(void *, int32_t, int32_t); /* 0x004A5680 */
    /* 0x004A6160: adapter to pharaoh_warship_move_to_attack; must synchronize
       normalized naval fields with the live record before returning. */
    void (*move_to_attack)(void *, int32_t, int32_t *);
} PharaohWarshipPatrolLive;

/* 0x004A6300: native secondary-action state machine. */
void pharaoh_warship_patrol_live(const PharaohWarshipPatrolLive *context,
    int32_t walker_id, int32_t *moving);
#endif
