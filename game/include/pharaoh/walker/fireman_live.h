#ifndef PHARAOH_FIREMAN_LIVE_H
#define PHARAOH_FIREMAN_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"

/* Fireman walker (Pharaoh.exe 0x0048DED0, type 10): roams from its fire
   station and, when the fire dispatch 0x0048E5E0 sends it, walks to a burning
   ruin and douses it until the ruin is gone. */
typedef struct PharaohFiremanLive {
    void *user_data;
    int32_t (*dispatch_to_fire)(void *,int32_t); /* 0x0048E5E0 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*road_within)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    int32_t (*move_cross_country)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    void (*patrol)(void *,int32_t); /* 0x004B1DF0 */
    void (*roam_update)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    void (*detach_slot)(void *,int32_t); /* 0x004B3250 */
    void (*move)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*cross_country_setup)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B4220 */
    void (*play_sound)(void *,int32_t); /* 0x0047D350 */
    int32_t (*direction_to)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0051CBA0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    int32_t *distance_x; /* 0x00D3B4FC */
    int32_t *distance_y; /* 0x00D3B4F8 */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    const int16_t *building_ids; /* 0x00B4E6FC */
    const int32_t (*image_groups)[2]; /* 0x00F55BB4, stride 8 */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohFiremanLive;
void pharaoh_walker_fireman_action_live(const PharaohFiremanLive *c); /* 0x0048DED0 */
#endif
