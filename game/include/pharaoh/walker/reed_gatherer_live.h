#ifndef PHARAOH_REED_GATHERER_LIVE_H
#define PHARAOH_REED_GATHERER_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"

typedef struct PharaohReedGathererLive {
    void *user_data;
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    int32_t (*find_reeds)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004867E0 */
    void (*detach_tile)(void *,int32_t); /* 0x004B5420 */
    void (*move_ticks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*update_reed_image)(void *,int32_t); /* 0x00486600 */
    void (*remove_route)(void *,int32_t); /* 0x004B3250 */
    uint8_t (*keep_resting)(void *,int32_t); /* 0x004A35E0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *gathering_blocked; /* 0x0078D7B0 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    const int32_t *grid_base; /* 0x00BCA2D8 */
    uint8_t *reed_growth; /* 0x00A43EAC */
    const int16_t *walker_grid; /* 0x00B350DC */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *walk_image; /* 0x00F55E14 */
    const int32_t *death_image; /* 0x00F55E1C */
    const int32_t *work_image; /* 0x00F55E24 */
    const int32_t *carry_image; /* 0x00F55E2C */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohReedGathererLive;
void pharaoh_walker_reed_gatherer_action_live(const PharaohReedGathererLive *c); /* 0x004AC9F0 */
#endif
