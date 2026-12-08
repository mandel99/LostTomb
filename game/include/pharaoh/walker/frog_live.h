#ifndef PHARAOH_FROG_LIVE_H
#define PHARAOH_FROG_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/runtime/random_generator.h"

/* Plague frog walker (Pharaoh.exe 0x004AFEB0): hops at half speed toward the house it
   was assigned to, crosses country onto it and displaces its residents. */
typedef struct PharaohFrogLive {
    void *user_data;
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*road_within)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*move_ticks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*remove_route)(void *,int32_t); /* 0x004B3250 */
    void (*set_cross_country)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B4220 */
    int32_t (*move_cross_country)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    void (*spawn_displaced)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x00459020 */
    void (*output_debug)(void *,const char *); /* OutputDebugStringA, IAT 0x0056F0F8 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *plague_countdown; /* 0x0078D7A8 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *walk_image; /* 0x00F570FC */
    const int32_t *death_image; /* 0x00F57114 */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    PharaohRandomGeneratorContext random; /* values 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohFrogLive;
void pharaoh_walker_frog_action_live(const PharaohFrogLive *c); /* 0x004AFEB0 */
#endif
