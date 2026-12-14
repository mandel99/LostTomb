#pragma once
#include "walker/RecordQueries.h"
#include "map/RoutingSearch.h"
#include "map/WaterRouting.h"
typedef int32_t (*FindRouteTarget)(void *,int32_t,int32_t,const int32_t *,int32_t);
typedef struct ClosestRouteContext {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    int16_t *routeOwners; /* 0x00D04E58 */
    const int32_t *gridOrigin; /* 0x00BCA2D8 */
    const int32_t *suppressFlood; /* 0x00605A3C */
    const int16_t *riverX,*riverY; /* 0x00784C8C/8E */
    RoutingSearchState *citizen;
    const WaterRoutingContext *water;
    void *userData;
    FindRouteTarget findRoad; /* 0x00519E30 */
    FindRouteTarget findMode4; /* 0x0051A220 */
    FindRouteTarget findFallback3; /* 0x005190A0 */
    FindRouteTarget findFallback2; /* 0x0051B220 */
    FindRouteTarget findMode9; /* 0x00518DD0 */
    FindRouteTarget findMode10; /* 0x0051D6D0 */
    int32_t (*findMode2)(void *,int32_t,int32_t,const int32_t *,int32_t,int32_t,int32_t); /* 0x0051A9D0 */
    int32_t (*buildLand)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x0051B400 */
    void (*buildWaterDistances)(void *,int32_t,int32_t); /* 0x0051D160 */
    int32_t (*buildWater)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x0051DC10 */
    int32_t (*buildSpecialShip)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint32_t); /* 0x0051D980 */
} ClosestRouteContext;
int32_t WalkerRouteToClosest(const ClosestRouteContext *,int32_t walker,const int32_t *targets,int32_t count); /* 0x004B28F0 */
int32_t WalkerRouteToClosestCallback(void *,int32_t,const int32_t *,int32_t);
