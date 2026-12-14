#pragma once
#include "map/AnimalRouting.h"

/* The extra signed cost grid at 0x00EBAB20 is distinct from land/citizen.
 * All routines require the original bordered 228*228 tile arrays.
 * Coordinates and candidate counts must be valid native inputs. */
typedef struct SecondaryRoadContext {
    const AnimalRoutingContext *routing;
    const int8_t *cost; /* 0x00EBAB20, 0xCB10 signed bytes */
} SecondaryRoadContext;
/* 0x0051B040 */
uint32_t MapReachableCitizen(const AnimalRoutingContext *,int32_t x,int32_t y,int32_t destX,int32_t destY);
/* 0x0051A030 */
uint32_t MapReachableSecondaryRoad(const SecondaryRoadContext *,int32_t x,int32_t y,int32_t destX,int32_t destY);
/* 0x00519840 */
uint32_t MapReachableLandRoad(const AnimalRoutingContext *,int32_t x,int32_t y,int32_t destX,int32_t destY);
/* 0x00519390 */
uint32_t MapReachableLandExcludeThree(const AnimalRoutingContext *,int32_t x,int32_t y,int32_t destX,int32_t destY);
/* 0x005195E0 */
uint32_t MapReachableLandRoadOrFive(const AnimalRoutingContext *,int32_t x,int32_t y,int32_t destX,int32_t destY);
/* 0x00517F20 */
uint32_t MapReachableLandExtended(const AnimalRoutingContext *,int32_t x,int32_t y,int32_t destX,int32_t destY);
/* 0x00518880 */
uint32_t MapReachableLandExtendedExcludeThree(const AnimalRoutingContext *,int32_t x,int32_t y,int32_t destX,int32_t destY);
/* 0x00519BE0 */
uint32_t MapReachableLandOpenTerrain(const AnimalRoutingContext *,int32_t x,int32_t y,int32_t destX,int32_t destY);
/* 0x0051A220: one-based target index, reverse index tie-break. */
int32_t MapFindSecondaryRoadTarget(const SecondaryRoadContext *,int32_t x,int32_t y,const int32_t *targets,int32_t count);
/* 0x00518DD0: one-based target index, reverse index tie-break. */
int32_t MapFindLandExtendedTarget(const AnimalRoutingContext *,int32_t x,int32_t y,const int32_t *targets,int32_t count);
