#ifndef PHARAOH_CARPENTER_LIVE_H
#define PHARAOH_CARPENTER_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/runtime/random_generator.h"

/* Carpenter walker (Pharaoh.exe 0x004A7600): roams from its guild until a monument
   job is found, walks onto the monument and works it through the monument helpers. */
typedef struct PharaohCarpenterLive {
    void *user_data;
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    int32_t (*queued_for_ferry)(void *,int32_t); /* 0x004A35E0 */
    int32_t (*find_job)(void *,int32_t,int32_t,int32_t); /* 0x004BC140 */
    void (*remove_route)(void *,int32_t); /* 0x004B3250 */
    int32_t (*road_within)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*roam_ticks)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    void (*move_ticks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*reset_travel)(void *,int32_t); /* 0x004F1CB0 */
    void (*pyramid_work)(void *,int32_t,int32_t); /* 0x004EF3A0 */
    void (*sphinx_work)(void *,int32_t,int32_t,int32_t); /* 0x00420130 */
    void (*obelisk_work)(void *,int32_t,int32_t,int32_t); /* 0x004E5D10 */
    void (*sun_temple_work)(void *,int32_t,int32_t,int32_t); /* 0x00541DE0 */
    void (*mausoleum_work)(void *,int32_t,int32_t,int32_t); /* 0x004E0050 */
    void (*caesareum_work)(void *,void *,int32_t,int32_t,int32_t); /* 0x00417940, receiver first */
    void (*lighthouse_work)(void *,void *,int32_t,int32_t,int32_t); /* 0x004E6E70, receiver first */
    void (*library_work)(void *,void *,int32_t,int32_t,int32_t); /* 0x0040F0D0, receiver first */
    void (*abu_simbel_work)(void *,void *,int32_t,int32_t,int32_t); /* 0x00401F50, receiver first */
    void (*abu_simbel_find)(void *,void *,int32_t,int32_t,int32_t,int32_t); /* 0x00401ED0, receiver first */
    void (*walk_on_ramp)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004F04D0 */
    void *caesareum; /* 0x006FD368 */
    void *lighthouse; /* 0x006DE548 */
    void *library; /* 0x006FD5D8 */
    void *abu_simbel; /* 0x006DE650 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    const int16_t *building_grid; /* 0x00B4E6FC */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *walk_image; /* 0x00F56174 */
    const int32_t *death_image; /* 0x00F5617C */
    const int32_t *work_image; /* 0x00F56184 */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    PharaohRandomGeneratorContext random; /* values 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohCarpenterLive;
void pharaoh_walker_carpenter_action_live(const PharaohCarpenterLive *c); /* 0x004A7600 */

/* Bricklayer walker (Pharaoh.exe 0x004A7EA0, walker type 80): roams from its
   guild 0xB2 until a pyramid or sphinx job is found, then lays blocks. */
typedef struct PharaohBricklayerLive {
    void *user_data;
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    int32_t (*queued_for_ferry)(void *,int32_t); /* 0x004A35E0 */
    int32_t (*find_job)(void *,int32_t,int32_t,int32_t); /* 0x004BC480 */
    void (*remove_route)(void *,int32_t); /* 0x004B3250 */
    int32_t (*road_within)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*roam_ticks)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    void (*move_ticks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*reset_travel)(void *,int32_t); /* 0x004F1CB0 */
    void (*temple_work)(void *,int32_t,int32_t,int32_t); /* 0x004EEF10 */
    void (*block_work)(void *,int32_t,int32_t); /* 0x004EEB60 */
    void (*sphinx_work)(void *,int32_t,int32_t,int32_t); /* 0x00420130 */
    void (*walk_on_ramp)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004F04D0 */
    void (*select_piece)(void *,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004F0EF0 */
    int32_t (*advance_travel)(void *,int32_t,int32_t); /* 0x004F1D10 */
    void (*snap_to_target)(void *,int32_t); /* 0x004F2410 */
    int32_t (*crt_random)(void *); /* 0x00562348 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    const int16_t *building_grid; /* 0x00B4E6FC */
    const uint32_t *terrain; /* 0x00AF598C */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *walk_image; /* 0x00F56054 */
    const int32_t *death_image; /* 0x00F5605C */
    const int32_t *work_image; /* 0x00F56064 */
    const int32_t *carry_image; /* 0x00F5606C */
    const int32_t *build_delay; /* 0x005E4EE8 */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    PharaohRandomGeneratorContext random; /* values 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohBricklayerLive;
void pharaoh_walker_bricklayer_action_live(const PharaohBricklayerLive *c); /* 0x004A7EA0 */

/* Stonemason walker (Pharaoh.exe 0x004A8800, walker type 81): roams from its
   guild 0xB3 until a monument job is found, then cuts stone at the site. */
typedef struct PharaohStonemasonLive {
    void *user_data;
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    int32_t (*queued_for_ferry)(void *,int32_t); /* 0x004A35E0 */
    int32_t (*find_job)(void *,int32_t,int32_t,int32_t); /* 0x004BC1E0 */
    void (*remove_route)(void *,int32_t); /* 0x004B3250 */
    int32_t (*road_within)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*roam_ticks)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    void (*move_ticks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*reset_travel)(void *,int32_t); /* 0x004F1CB0 */
    void (*queue_surface_refresh)(void *,int32_t); /* 0x004F60D0 */
    void (*publish_surface_queue)(void *); /* 0x004F6130 */
    void (*detach_from_tile)(void *,int32_t); /* 0x004B5420 */
    void (*attach_to_tile)(void *,int32_t); /* 0x004B52F0 */
    void (*temple_work)(void *,int32_t,int32_t,int32_t); /* 0x004EEF10 */
    void (*block_work)(void *,int32_t,int32_t); /* 0x004EEB60 */
    void (*sphinx_work)(void *,int32_t,int32_t,int32_t); /* 0x00420130 */
    void (*obelisk_work)(void *,int32_t,int32_t,int32_t); /* 0x004E5D10 */
    void (*sun_temple_work)(void *,int32_t,int32_t,int32_t); /* 0x00541DE0 */
    void (*mausoleum_work)(void *,int32_t,int32_t,int32_t); /* 0x004E0050 */
    void (*caesareum_work)(void *,void *,int32_t,int32_t,int32_t); /* 0x00417940, receiver first */
    void (*royal_tomb_work)(void *,void *,int32_t,int32_t,int32_t); /* 0x00547E20, receiver first */
    void (*lighthouse_work)(void *,void *,int32_t,int32_t,int32_t); /* 0x004E6E70, receiver first */
    void (*library_work)(void *,void *,int32_t,int32_t,int32_t); /* 0x0040F0D0, receiver first */
    void (*abu_simbel_work)(void *,void *,int32_t,int32_t,int32_t); /* 0x00401F50, receiver first */
    void (*walk_on_ramp)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004F04D0 */
    void (*select_piece)(void *,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004F0EF0 */
    void (*arrive_part)(void *,int32_t); /* 0x004F2230 */
    int32_t (*advance_travel)(void *,int32_t,int32_t); /* 0x004F1D10 */
    void (*snap_to_target)(void *,int32_t); /* 0x004F2410 */
    int32_t (*crt_random)(void *); /* 0x00562348 */
    void *caesareum; /* 0x006FD368 */
    void *small_tomb; /* 0x006F9320 */
    void *medium_tomb; /* 0x006F5648 */
    void *large_tomb; /* 0x006DE9E0 */
    void *grand_tomb; /* 0x006E9188 */
    void *lighthouse; /* 0x006DE548 */
    void *library; /* 0x006FD5D8 */
    void *abu_simbel; /* 0x006DE650 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    const int16_t *building_grid; /* 0x00B4E6FC */
    const uint32_t *terrain; /* 0x00AF598C */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *walk_image; /* 0x00F5619C */
    const int32_t *death_image; /* 0x00F561A4 */
    const int32_t *work_image; /* 0x00F561AC */
    const int32_t *carry_image; /* 0x00F561C4 */
    const int32_t *build_delay; /* 0x005E4EE8 */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    PharaohRandomGeneratorContext random; /* values 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohStonemasonLive;
void pharaoh_walker_stonemason_action_live(const PharaohStonemasonLive *c); /* 0x004A8800 */
#endif
