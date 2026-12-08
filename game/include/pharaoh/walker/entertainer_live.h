#ifndef PHARAOH_ENTERTAINER_LIVE_H
#define PHARAOH_ENTERTAINER_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"

/* Entertainer walker (Pharaoh.exe 0x00490E00, types 15-18 and 105): leaves its
   school across country, walks to the venue the destination search picks and
   performs there, or roams and walks home. */
typedef struct PharaohEntertainerLive {
    void *user_data;
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*road_within)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*cross_country_setup)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B4220 */
    int32_t (*cross_country_advance)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    int32_t (*find_venue)(void *,int32_t); /* 0x00467450 */
    void (*update_show_days)(void *,int32_t); /* 0x00468530 */
    void (*remove_route)(void *,int32_t); /* 0x004B3250 */
    void (*roam_ticks)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    void (*move_ticks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    uint8_t (*queued_for_ferry)(void *,int32_t); /* 0x004A35E0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t (*image_groups)[2]; /* 0x00F55BB4, stride 8 */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohEntertainerLive;
void pharaoh_walker_entertainer_action_live(const PharaohEntertainerLive *c); /* 0x00490E00 */
#endif
