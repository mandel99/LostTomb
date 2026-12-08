#ifndef PHARAOH_SPEAR_LIVE_H
#define PHARAOH_SPEAR_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/military/legion_orders.h"

typedef struct PharaohSpearLive {
    void *user_data;
    int32_t (*move_cross_country)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    int32_t (*hit_target)(void *,int32_t); /* 0x004B5770 */
    int32_t (*facing_away)(void *,int32_t,int32_t); /* 0x004B1D10 */
    void (*die)(void *,int32_t); /* 0x004B5050 */
    void (*killed)(void *,int32_t); /* 0x004B7AB0 */
    void (*play_sound)(void *,int32_t); /* 0x0047D350 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    const int32_t *enemy_spear_image; /* 0x00F56F1C */
    const int32_t *enemy_spear_shadow; /* 0x00F56F14 */
    const int32_t *spear_image; /* 0x00F55CEC */
    const int32_t *spear_shadow; /* 0x00F55CF4 */
    PharaohNativeLegionRecord *formations; /* 0x00BCB9C8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohSpearLive;
void pharaoh_walker_spear_action_live(const PharaohSpearLive *c); /* 0x004A1EF0 */
#endif
