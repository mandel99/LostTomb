#ifndef PHARAOH_TERRAIN_CHECK_LIVE_H
#define PHARAOH_TERRAIN_CHECK_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"
#include <stdint.h>
typedef struct PharaohTerrainCheckLive {
    PharaohWalkerQueryRecord *walkers; /* BCD5F8 */
    const PharaohBuildingTypeRecord *buildings; /* 7999D8 */
    const int32_t *direction_offsets; /* 5F80FC */
    const int16_t *building_ids; /* B4E6FC */
    const uint32_t *terrain; /* AF598C */
    const int8_t *boat_routes,*military_routes,*restricted_routes,*land_routes; /* ED4140, EC7630, EBAB20, EE0C50 */
    const uint8_t *tick; /* 78D7CC */
    const int32_t *map_origin,*mode; /* BCA2D8, BCD5E8 */
    void *user;
    void (*heat)(void *,int32_t,int32_t); /* 4690F0 */
    void (*nearest)(void *,int32_t *,int32_t *); /* 4AD880 */
    void (*detach_tile)(void *,int32_t); /* 4B5420 */
    void (*attach_tile)(void *,int32_t); /* 4B52F0 */
    void (*detach_slot)(void *,int32_t); /* 4B3250 */
    int32_t (*find_ferry)(void *,int32_t,int32_t); /* 4B3470 */
    int32_t (*queue_full)(void *,uint8_t); /* 4F6650, queue base EAAF68, stride 224 */
    void (*queue_push)(void *,uint8_t,int32_t *); /* 4F65B0 */
    void (*route_step)(void *,int32_t); /* 4B33D0 */
    void (*move_next)(void *,int32_t); /* 4B3C60 */
} PharaohTerrainCheckLive;
void pharaoh_walker_check_next_terrain_live(const PharaohTerrainCheckLive *,int32_t); /* 004B3530 */
#endif
