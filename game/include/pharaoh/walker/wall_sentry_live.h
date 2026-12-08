#ifndef PHARAOH_WALL_SENTRY_LIVE_H
#define PHARAOH_WALL_SENTRY_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"

/* Wall sentry walker (Pharaoh.exe 0x00497450, type 42): leaves its tower,
   patrols the walls and gatehouses around it and throws javelins at the
   targets in range; off the walls it dies. */
typedef struct PharaohWallSentryLive {
    void *user_data;
    int32_t (*check_target)(void *,int32_t); /* 0x00497CF0 */
    void (*play_sound)(void *,int32_t,int32_t,int32_t); /* 0x0053B4A0 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*find_roam_tile)(void *,int32_t); /* 0x00497A30 */
    void (*move)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*detach_from_tile)(void *,int32_t); /* 0x004B5420 */
    void (*attach_to_tile)(void *,int32_t); /* 0x004B52F0 */
    void (*detach_slot)(void *,int32_t); /* 0x004B3250 */
    void (*advance_ticks)(void *,int32_t,int32_t); /* 0x004B28A0 */
    int32_t (*find_target)(void *,int32_t,int32_t); /* 0x00499B50 */
    int32_t (*target_direction)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0051CD80 */
    int32_t (*create_projectile)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B45C0 */
    int32_t (*queued_for_ferry)(void *,int32_t); /* 0x004A35E0, AL only */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    const int32_t *grid_origin; /* 0x00BCA2D8 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const uint8_t *shot_offsets; /* 0x005D050C, 128 bytes */
    const int32_t (*image_groups)[2]; /* 0x00F55BB4, stride 8 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohWallSentryLive;
void pharaoh_walker_wall_sentry_action_live(const PharaohWallSentryLive *c); /* 0x00497450 */
#endif
