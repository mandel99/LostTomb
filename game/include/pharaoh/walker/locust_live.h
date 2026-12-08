#ifndef PHARAOH_LOCUST_LIVE_H
#define PHARAOH_LOCUST_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/runtime/random_generator.h"

/* Locust swarm walker (Pharaoh.exe 0x004B03B0, type 107): routes to its
   target farm, eats its progress while the locust countdown lasts and then
   flies off toward the far side of the map. */
typedef struct PharaohLocustLive {
    void *user_data;
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    void (*route_start)(void *,int32_t); /* 0x004B2D20 */
    void (*move)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*detach_slot)(void *,int32_t); /* 0x004B3250 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *locust_countdown; /* 0x0078D79C */
    const int32_t *map_width; /* 0x00BCA2D0 */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    const int32_t (*image_groups)[2]; /* 0x00F55BB4, stride 8 */
    PharaohRandomGeneratorContext random; /* 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohLocustLive;
void pharaoh_walker_locust_action_live(const PharaohLocustLive *c); /* 0x004B03B0 */
#endif
