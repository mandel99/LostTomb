#ifndef PHARAOH_WALKER_ROUTE_CLOSEST_H
#define PHARAOH_WALKER_ROUTE_CLOSEST_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/map/routing_search.h"
#include "pharaoh/map/water_routing.h"
typedef int32_t (*PharaohFindRouteTarget)(void *,int32_t,int32_t,const int32_t *,int32_t);
typedef struct PharaohClosestRouteContext {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    int16_t *route_owners; /* 0x00D04E58 */
    const int32_t *grid_origin; /* 0x00BCA2D8 */
    const int32_t *suppress_flood; /* 0x00605A3C */
    const int16_t *river_x,*river_y; /* 0x00784C8C/8E */
    PharaohRoutingSearchState *citizen;
    const PharaohWaterRoutingContext *water;
    void *user_data;
    PharaohFindRouteTarget find_road; /* 0x00519E30 */
    PharaohFindRouteTarget find_mode4; /* 0x0051A220 */
    PharaohFindRouteTarget find_fallback3; /* 0x005190A0 */
    PharaohFindRouteTarget find_fallback2; /* 0x0051B220 */
    PharaohFindRouteTarget find_mode9; /* 0x00518DD0 */
    PharaohFindRouteTarget find_mode10; /* 0x0051D6D0 */
    int32_t (*find_mode2)(void *,int32_t,int32_t,const int32_t *,int32_t,int32_t,int32_t); /* 0x0051A9D0 */
    int32_t (*build_land)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x0051B400 */
    void (*build_water_distances)(void *,int32_t,int32_t); /* 0x0051D160 */
    int32_t (*build_water)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x0051DC10 */
    int32_t (*build_special_ship)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint32_t); /* 0x0051D980 */
} PharaohClosestRouteContext;
int32_t pharaoh_walker_route_to_closest(const PharaohClosestRouteContext *,int32_t walker,const int32_t *targets,int32_t count); /* 0x004B28F0 */
int32_t pharaoh_walker_route_to_closest_callback(void *,int32_t,const int32_t *,int32_t);
#endif
