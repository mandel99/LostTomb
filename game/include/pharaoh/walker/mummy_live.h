#ifndef PHARAOH_MUMMY_LIVE_H
#define PHARAOH_MUMMY_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/runtime/random_generator.h"

typedef struct PharaohMummyLive {
    void *user_data;
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*create)(void *,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B4800 */
    void (*init_roaming)(void *,int32_t); /* 0x004B1DF0 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    int32_t (*road_within)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*roam_ticks)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    PharaohRandomGeneratorContext random; /* values 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *mummy_limit; /* 0x0078D798 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *walk_image; /* 0x00F5718C */
    const int32_t *death_image; /* 0x00F57194 */
    const int32_t *attack_image; /* 0x00F5719C */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohMummyLive;
void pharaoh_walker_mummy_action_live(const PharaohMummyLive *c); /* 0x004B0EC0 */
#endif
