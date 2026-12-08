#ifndef PHARAOH_LAW_WALKERS_LIVE_H
#define PHARAOH_LAW_WALKERS_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"

typedef struct PharaohConstableLive {
    void *user_data;
    void (*look_for_criminals)(void *,int32_t); /* 0x0048E6F0 */
    void (*play_sound)(void *,int32_t,int32_t,int32_t); /* 0x0053B4A0 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*road_within)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*set_cross_country)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B4220 */
    int32_t (*move_cross_country)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    void (*init_roaming)(void *,int32_t); /* 0x004B1DF0 */
    void (*roam_ticks)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    void (*remove_route)(void *,int32_t); /* 0x004B3250 */
    void (*move_ticks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    int32_t (*target_lost)(void *,int32_t); /* 0x004B46B0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    const int16_t *building_grid; /* 0x00B4E6FC */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *walk_image; /* 0x00F55D8C */
    const int32_t *death_image; /* 0x00F55D94 */
    const int32_t *attack_image; /* 0x00F55D9C */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohConstableLive;
void pharaoh_walker_constable_action_live(const PharaohConstableLive *c); /* 0x004ABE40 */

/* The magistrate shares the constable states without the criminal search and sounds;
   it fights with its walking frames. The common image cells are unused. */
typedef struct PharaohMagistrateLive {
    PharaohConstableLive common;
    const int32_t *walk_image; /* 0x00F5638C */
    const int32_t *death_image; /* 0x00F56394 */
} PharaohMagistrateLive;
void pharaoh_walker_magistrate_action_live(const PharaohMagistrateLive *c); /* 0x004AC450 */
#endif
