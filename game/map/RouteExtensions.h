#pragma once
#include "map/AnimalRouting.h"
#include "map/WaterRouting.h"
uint32_t MapReachableUnrestricted(const AnimalRoutingContext *,int32_t,int32_t,int32_t,int32_t); /* 0x005186D0 */
uint32_t WaterRoutingFillEight(const WaterRoutingContext *,int32_t,int32_t); /* 0x0051D160 */
uint32_t MapReachableLandCostSix(const AnimalRoutingContext *,int32_t,int32_t,int32_t,int32_t); /* 0x0051D420 */
int32_t MapFindLandCostSixTarget(const AnimalRoutingContext *,int32_t,int32_t,const int32_t *,int32_t); /* 0x0051D6D0 */
typedef struct RouteBacktrackContext {
    const int32_t *distance; /* 0x00EED760 */
    int32_t *source; /* 0x00EAE004 */
    const int32_t *origin; /* 0x00BCA2D8 */
    const int32_t *directionSteps; /* 0x005F80FC, eight mutable data words */
    uint8_t *scratch; /* 0x00F533C8, 500 bytes */
    uint8_t (*routes)[500]; /* 0x00C8AD38 */
} RouteBacktrackContext;
int32_t MapBacktrackDirectional(const RouteBacktrackContext *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x0051D980 */
