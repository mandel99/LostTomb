#ifndef PHARAOH_WALKER_ROUTE_TO_DESTINATION_LIVE_H
#define PHARAOH_WALKER_ROUTE_TO_DESTINATION_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/map/animal_routing.h"
#include "pharaoh/map/water_routing.h"
#include "pharaoh/military/native_orders.h"
typedef uint32_t (*PharaohDestinationReach)(void *,int32_t,int32_t,int32_t,int32_t);
typedef struct PharaohRouteDestinationLive {
    PharaohWalkerQueryRecord *walkers; /* 00BCD5F8, stride 184h */
    int16_t *route_owners; /* 00D04E58, 1000 slots */
    const int32_t *suppress_flood; /* 00605A3C */
    const int16_t *flood_x,*flood_y; /* 00784C8C, 00784C8E */
    const PharaohAnimalRoutingContext *animal;
    const PharaohWaterRoutingContext *water;
    const PharaohNativeOrderRouteContext *legion;
    void *user;
    /* Bind prior batches' typed owners to these native argument adapters. */
    PharaohDestinationReach citizen,secondary_road,land_road,land_exclude_three,land_road_or_five,land_extended,land_extended_exclude_three,land_open_terrain,unrestricted,land_cost_six;
    uint32_t (*water_eight)(void *,int32_t,int32_t); /* 0051D160 */
    int32_t (*land_path)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0051B400 */
    int32_t (*water_path)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0051DC10 */
    int32_t (*directional_path)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0051D980 */
} PharaohRouteDestinationLive;
void pharaoh_walker_route_to_destination_live(const PharaohRouteDestinationLive *,int32_t); /* 004B2D20 */
#endif
