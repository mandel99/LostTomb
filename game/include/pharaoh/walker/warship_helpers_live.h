#ifndef PHARAOH_WARSHIP_HELPERS_LIVE_H
#define PHARAOH_WARSHIP_HELPERS_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"

/* Warship action helpers called from 0x004A7030. */
typedef struct PharaohWarshipHelpersLive {
    void *user_data;
    uint32_t (*water_tile_next_to)(void *,int32_t,int32_t,int32_t); /* 0x004806C0 */
    void (*detach_slot)(void *,int32_t); /* 0x004B3250 */
    void (*update_boat_speed)(void *,int32_t,int32_t); /* 0x004A5680 */
    int32_t (*order_rank)(void *,int32_t); /* 0x004069E0 */
    int32_t (*find_best_dock)(void *,int32_t); /* 0x00406A30 */
    void (*assign_dock)(void *,int32_t); /* 0x004A45D0 */
    void (*enqueue)(void *,int32_t,int32_t); /* 0x004A4340 */
    int32_t (*find_enemy)(void *,int32_t,int32_t); /* 0x004BCAE0 */
    int32_t (*fire_projectile)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B45C0 */
    int32_t (*nearest_enemy)(void *,int32_t,int32_t); /* 0x004BCD60 */
    uint8_t (*target_direction)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0051CD80 */
    uint8_t (*general_direction)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0051CBA0 */
    int32_t *result_x; /* 0x00D3B4E4 */
    int32_t *result_y; /* 0x00D3B4E0 */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    const uint8_t *route_bytes; /* 0x00C8AD38, 500 bytes per slot */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohWarshipHelpersLive;
void pharaoh_warship_wait_at_wharf_live(const PharaohWarshipHelpersLive *c,int32_t walker_id,int32_t *moving); /* 0x004A58E0 */
void pharaoh_warship_return_to_dock_live(const PharaohWarshipHelpersLive *c,int32_t walker_id,int32_t *moving); /* 0x004A6B40 */
void pharaoh_warship_fire_at_enemy_live(const PharaohWarshipHelpersLive *c,int32_t walker_id); /* 0x004A6BF0 */
void pharaoh_warship_face_enemy_live(const PharaohWarshipHelpersLive *c,int32_t walker_id); /* 0x004A6CC0 */
uint32_t pharaoh_walker_peek_route_direction_live(const PharaohWarshipHelpersLive *c,int32_t walker_id); /* 0x004B3340 */
#endif
