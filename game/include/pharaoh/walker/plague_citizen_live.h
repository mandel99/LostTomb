#ifndef PHARAOH_PLAGUE_CITIZEN_LIVE_H
#define PHARAOH_PLAGUE_CITIZEN_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"

typedef struct PharaohPlagueCitizenLive {
    void *user_data;
    int32_t (*road_within)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*set_cross_country)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B4220 */
    int32_t (*move_cross_country)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    void (*init_roaming)(void *,int32_t); /* 0x004B1DF0 */
    void (*roam_ticks)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *shadow_image; /* 0x00F55F54 */
    const int32_t *citizen_image; /* 0x00F56344 */
    const int32_t *death_image; /* 0x00F56354 */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const int16_t *building_grid; /* 0x00B4E6FC */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohPlagueCitizenLive;
void pharaoh_walker_plague_citizen_action_live(const PharaohPlagueCitizenLive *c); /* 0x004AF4E0 */

typedef struct PharaohShowmanRetireLive {
    const int32_t *current_walker; /* 0x00D056F8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohShowmanRetireLive;
void pharaoh_walker_showman_retire_live(const PharaohShowmanRetireLive *c); /* 0x004AF4C0 */
#endif
