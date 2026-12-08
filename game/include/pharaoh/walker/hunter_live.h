#ifndef PHARAOH_HUNTER_LIVE_H
#define PHARAOH_HUNTER_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"

/* Hunter walker (Pharaoh.exe 0x004A2430): searches for reachable game, closes in,
   shoots it, packs the carcass and carries 100 units back to its lodge. */
typedef struct PharaohHunterLive {
    void *user_data;
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*find_prey)(void *,int32_t,int32_t,int32_t); /* 0x004A2320 */
    void (*remove_route)(void *,int32_t); /* 0x004B3250 */
    void (*move_ticks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    int32_t (*target_direction)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0051CD80 */
    void (*play_sound)(void *,int32_t,int32_t,int32_t); /* 0x0053B4A0 */
    int32_t (*create_projectile)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B45C0 */
    int32_t (*queued_for_ferry)(void *,int32_t); /* 0x004A35E0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const uint8_t *palette; /* 0x00784CB0 */
    int32_t *distance_x; /* 0x00D3B4FC */
    int32_t *distance_y; /* 0x00D3B4F8 */
    const int32_t *image_groups; /* 0x00F55BB4, 8-byte entries */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohHunterLive;
void pharaoh_walker_hunter_action_live(const PharaohHunterLive *c); /* 0x004A2430 */
#endif
