#ifndef PHARAOH_TERRAIN_CHECK_LIVE_H
#define PHARAOH_TERRAIN_CHECK_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"
#include <stdint.h>
typedef struct PharaohTerrainCheckLive {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *direction_offsets; /* 0x005F80FC */
    const int16_t *building_ids; /* 0x00B4E6FC */
    const uint32_t *terrain; /* 0x00AF598C */
    const int8_t *boat_routes; /* 0x00ED4140 */
    const int8_t *military_routes; /* 0x00EC7630 */
    const int8_t *restricted_routes; /* 0x00EBAB20 */
    const int8_t *land_routes; /* 0x00EE0C50 */
    const uint8_t *tick; /* 0x0078D7CC */
    const int32_t *map_origin; /* 0x00BCA2D8 */
    const int32_t *mode; /* 0x00BCD5E8 */
    void *user;
    void (*heat)(void *,int32_t,int32_t); /* 0x004690F0 */
    void (*nearest)(void *,int32_t *,int32_t *); /* 0x004AD880 */
    void (*detach_tile)(void *,int32_t); /* 0x004B5420 */
    void (*attach_tile)(void *,int32_t); /* 0x004B52F0 */
    void (*detach_slot)(void *,int32_t); /* 0x004B3250 */
    int32_t (*find_ferry)(void *,int32_t,int32_t); /* 0x004B3470 */
    /* The queues start at 0x00EAAF68, 224 bytes apart. */
    int32_t (*queue_full)(void *,uint8_t); /* 0x004F6650 */
    void (*queue_push)(void *,uint8_t,int32_t *); /* 0x004F65B0 */
    void (*route_step)(void *,int32_t); /* 0x004B33D0 */
    void (*move_next)(void *,int32_t); /* 0x004B3C60 */
} PharaohTerrainCheckLive;
void pharaoh_walker_check_next_terrain_live(const PharaohTerrainCheckLive *context,int32_t id); /* 004B3530 */
#endif
