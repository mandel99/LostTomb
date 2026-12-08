#ifndef PHARAOH_WALKER_ROUTE_TO_DESTINATION_LIVE_H
#define PHARAOH_WALKER_ROUTE_TO_DESTINATION_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/map/animal_routing.h"
#include "pharaoh/map/water_routing.h"
#include "pharaoh/military/native_orders.h"
typedef uint32_t (*PharaohDestinationReach)(void *,int32_t,int32_t,int32_t,int32_t);
typedef struct PharaohRouteDestinationLive {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8, stride 0x184 */
    int16_t *route_owners;          /* 0x00D04E58, 1000 slots */
    const int32_t *suppress_flood;  /* 0x00605A3C */
    const int16_t *flood_x;         /* 0x00784C8C */
    const int16_t *flood_y;         /* 0x00784C8E */
    const PharaohAnimalRoutingContext *animal;
    const PharaohWaterRoutingContext *water;
    const PharaohNativeOrderRouteContext *legion;
    void *user;
    /* Bind prior batches' typed owners to these native argument adapters. */
    PharaohDestinationReach citizen;                   /* 0x0051B040 */
    PharaohDestinationReach secondary_road;            /* 0x0051A030 */
    PharaohDestinationReach land_road;                 /* 0x00519840 */
    PharaohDestinationReach land_exclude_three;        /* 0x00519390 */
    PharaohDestinationReach land_road_or_five;         /* 0x005195E0 */
    PharaohDestinationReach land_extended;             /* 0x00517F20 */
    PharaohDestinationReach land_extended_exclude_three; /* 0x00518880 */
    PharaohDestinationReach land_open_terrain;         /* 0x00519BE0 */
    PharaohDestinationReach unrestricted;              /* 0x005186D0 */
    PharaohDestinationReach land_cost_six;             /* 0x0051D420 */
    uint32_t (*water_eight)(void *,int32_t,int32_t); /* 0051D160 */
    int32_t (*land_path)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0051B400 */
    int32_t (*water_path)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0051DC10 */
    int32_t (*directional_path)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0051D980 */
} PharaohRouteDestinationLive;
void pharaoh_walker_route_to_destination_live(const PharaohRouteDestinationLive *,int32_t); /* 004B2D20 */
#endif
