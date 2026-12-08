#ifndef PHARAOH_BIRD_LIVE_H
#define PHARAOH_BIRD_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/runtime/random_generator.h"

/* Bird flock walker (Pharaoh.exe 0x0049B750, type 68): grazes near its
   herd's gathering tile, flies to a free spot around it and reacts to
   hunters through the shared herd reaction 0x004EB000. */
typedef struct PharaohBirdLive {
    void *user_data;
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    void (*move)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*detach_slot)(void *,int32_t); /* 0x004B3250 */
    void (*react)(void *,int32_t); /* 0x004EB000 */
    void (*die)(void *,int32_t); /* 0x004B5050 */
    int32_t (*find_spot)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004EAB10 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const uint32_t *current_player; /* 0x00EAAC28 */
    uint8_t *players; /* 0x00EA1870, stride 0x49D8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    const int32_t (*image_groups)[2]; /* 0x00F55BB4, stride 8 */
    const int32_t (*spot_offsets)[2]; /* 0x005CDB78, 16 pairs */
    PharaohRandomGeneratorContext random; /* 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    const uint8_t *formations; /* 0x00BCB9C8, stride 144 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohBirdLive;
void pharaoh_walker_bird_action_live(const PharaohBirdLive *c); /* 0x0049B750 */
#endif
