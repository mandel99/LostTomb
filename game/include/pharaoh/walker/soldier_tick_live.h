#ifndef PHARAOH_SOLDIER_TICK_LIVE_H
#define PHARAOH_SOLDIER_TICK_LIVE_H
#include <stdint.h>
#include <stddef.h>
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/military/legion_orders.h"
#include "pharaoh/walker/tile_chain.h"
#include "pharaoh/walker/combat_steps.h"
#include "pharaoh/walker/projectile_create.h"

typedef struct PharaohSoldierTickPlayer {
    uint8_t reserved_0000[0x4634];
    uint32_t soldier_ticks;
    uint8_t reserved_4638[0x47];
    uint8_t sound_timer_a, sound_timer_b;
    uint8_t reserved_4681[0x49d8 - 0x4681];
} PharaohSoldierTickPlayer;
/* Anchored at first accessed property, not at the start of the full table. */
typedef struct PharaohSoldierTickProperty {
    int32_t search_radius, search_interval;
    uint32_t speed;
    uint8_t reserved_0c[0x38 - 0xc];
} PharaohSoldierTickProperty;
typedef struct PharaohSoldierLayoutSpot {
    int16_t x; uint16_t reserved_02; int16_t y; uint16_t reserved_06;
} PharaohSoldierLayoutSpot;
typedef struct PharaohSoldierTickContext {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    PharaohSoldierTickPlayer *players; /* 0x00EA1870 */
    PharaohNativeLegionRecord *formations; /* 0x00BCB9C8 */
    const PharaohSoldierTickProperty *properties; /* 0x007090E4, stride 0x38 */
    const PharaohSoldierLayoutSpot *layout; /* 0x005CD6F8, stride 8 */
    const int32_t *target_x, *target_y; /* 0x00D3B4E4, 0x00D3B4E0 */
    int16_t *slot_walkers;
    const PharaohWalkerMeleeContext *melee;
    PharaohWalkerTileChainContext *tile_chain;
    PharaohProjectileCreateContext *projectiles;
    uint32_t *best_distance, *distance_dx, *distance_dy; /* 0x00BCD5EC 0x00D3B4FC 0x00D3B4F8 */
    void *user;
    /* 00499E50 remains untranslated. 004A5DA0 binds the prior batch's owner. */
    int32_t (*find_ranged_target)(void *, int32_t, int32_t);
    void (*move)(void *, int32_t, uint32_t);
    /* 0051CD80 adapter: deliver native AL, including native error handling. */
    uint8_t (*target_direction)(void *, int32_t, int32_t, int32_t, int32_t);
} PharaohSoldierTickContext;
void pharaoh_soldier_tick_live(PharaohSoldierTickContext *c); /* 0x004991A0 */
#endif
