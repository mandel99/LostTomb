#ifndef PHARAOH_TOMB_ARTISAN_LIVE_H
#define PHARAOH_TOMB_ARTISAN_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/runtime/random_generator.h"

/* Tomb artisan walker (Pharaoh.exe 0x004B0760): roams from its guild until a paint or
   lamp task is found, walks onto the royal tomb and works it through the tomb objects. */
typedef struct PharaohTombArtisanLive {
    void *user_data;
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    int32_t (*queued_for_ferry)(void *,int32_t); /* 0x004A35E0 */
    int32_t (*find_paint_task)(void *,int32_t,int32_t,int32_t); /* 0x004BC2E0 */
    int32_t (*find_lamp_task)(void *,int32_t,int32_t,int32_t); /* 0x004BC3B0 */
    void (*remove_route)(void *,int32_t); /* 0x004B3250 */
    int32_t (*road_within)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*roam_ticks)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    void (*move_ticks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*work_tick)(void *,void *,int32_t,int32_t,int32_t); /* 0x00547E20, receiver first */
    void *small_tomb; /* 0x006F9320 */
    void *medium_tomb; /* 0x006F5648 */
    void *large_tomb; /* 0x006DE9E0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    const int16_t *building_grid; /* 0x00B4E6FC */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *walk_image; /* 0x00F57164 */
    const int32_t *death_image; /* 0x00F5716C */
    const int32_t *work_image; /* 0x00F5717C */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    PharaohRandomGeneratorContext random; /* values 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohTombArtisanLive;
void pharaoh_walker_tomb_artisan_action_live(const PharaohTombArtisanLive *c); /* 0x004B0760 */
#endif
