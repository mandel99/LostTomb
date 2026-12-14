#pragma once
#include "walker/RecordQueries.h"
#include "map/AnimalRouting.h"
#include "map/WaterRouting.h"
#include "military/NativeOrders.h"
typedef uint32_t (*DestinationReach)(void *,int32_t,int32_t,int32_t,int32_t);
typedef struct RouteDestinationLive {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8, stride 0x184 */
    int16_t *routeOwners;          /* 0x00D04E58, 1000 slots */
    const int32_t *suppressFlood;  /* 0x00605A3C */
    const int16_t *floodX;         /* 0x00784C8C */
    const int16_t *floodY;         /* 0x00784C8E */
    const AnimalRoutingContext *animal;
    const WaterRoutingContext *water;
    const NativeOrderRouteContext *legion;
    void *user;
    /* Bind prior batches' typed owners to these native argument adapters. */
    DestinationReach citizen;                   /* 0x0051B040 */
    DestinationReach secondaryRoad;            /* 0x0051A030 */
    DestinationReach landRoad;                 /* 0x00519840 */
    DestinationReach landExcludeThree;        /* 0x00519390 */
    DestinationReach landRoadOrFive;         /* 0x005195E0 */
    DestinationReach landExtended;             /* 0x00517F20 */
    DestinationReach landExtendedExcludeThree; /* 0x00518880 */
    DestinationReach landOpenTerrain;         /* 0x00519BE0 */
    DestinationReach unrestricted;              /* 0x005186D0 */
    DestinationReach landCostSix;             /* 0x0051D420 */
    uint32_t (*waterEight)(void *,int32_t,int32_t); /* 0051D160 */
    int32_t (*landPath)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0051B400 */
    int32_t (*waterPath)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0051DC10 */
    int32_t (*directionalPath)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0051D980 */
} RouteDestinationLive;
void WalkerRouteToDestinationLive(const RouteDestinationLive *,int32_t); /* 004B2D20 */
