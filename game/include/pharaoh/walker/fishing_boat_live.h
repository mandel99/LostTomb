#ifndef PHARAOH_FISHING_BOAT_LIVE_H
#define PHARAOH_FISHING_BOAT_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"

/* Fishing boat walker (Pharaoh.exe 0x004937A0, type 25): claims a free
   wharf, sails to the nearest fishing point, fishes there and brings the
   catch back to the wharf. */
typedef struct PharaohFishingBoatLive {
    void *user_data;
    int32_t (*find_wharf)(void *,int32_t); /* 0x00480B80 */
    void (*water_tile_next_to)(void *,int32_t,int32_t,int32_t); /* 0x004806C0 */
    void (*detach_slot)(void *,int32_t); /* 0x004B3250 */
    void (*move)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    int32_t (*space_blocked)(void *,int32_t); /* 0x00480D60 */
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*scale_to_percent)(void *,int32_t,int32_t); /* 0x004CDE60 */
    int32_t (*find_fishing_point)(void *,int32_t); /* 0x00480C60 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    const int32_t *sweep_countdown; /* 0x0078D7B0 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    const int32_t *labor_models; /* 0x00705EB8, 40-byte entries, laborers first */
    const int32_t (*image_groups)[2]; /* 0x00F55BB4, stride 8 */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohFishingBoatLive;
void pharaoh_walker_fishing_boat_action_live(const PharaohFishingBoatLive *c); /* 0x004937A0 */
#endif
