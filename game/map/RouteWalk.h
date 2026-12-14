#pragma once

#include "map/RouteTilePlacement.h"
#include "map/ConstructionRoutes.h"

typedef struct RouteCoordinateDelta { int32_t x,y; } RouteCoordinateDelta;
_Static_assert(sizeof(RouteCoordinateDelta)==8 &&
    offsetof(RouteCoordinateDelta,y)==4,"native route coordinate pairs");

typedef struct RouteWalkContext {
    const RouteTilePlacementContext *tiles;
    const ConstructionRouteQueries *queries;
    const int32_t *mapOrigin; /* 0x00BCA2D8 */
    const uint32_t *distances; /* 0x00EED760 */
    uint32_t *currentTile; /* 0x00EAE000, distinct from surface BC9768 */
    const int32_t (*preferredDirections)[4]; /* 0x005F815C, 8 rows */
    const int32_t *tileDeltas; /* 0x005F80FC */
    const RouteCoordinateDelta *coordinateDeltas; /* 0x005F811C */
} RouteWalkContext;

/* Whole0051C930, physical cdecl(unused,targetX,targetY,x,y,mode).
 * First argument is never read. Full EAX0/1. Mode0 paints road,2 counts,
 * 3 paints canal; all other modes still walk the actual live distances.
 * Borrow the native priority/delta tables, not a replacement path policy. */
uint32_t MapPlaceRoutedBuilding(const RouteWalkContext *,
    int32_t targetX,int32_t targetY,int32_t x,int32_t y,int32_t mode);
