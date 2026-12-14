#pragma once

#include "building/ConstructionUndo.h"
#include "map/LandRouteFill.h"
#include "map/RouteWalk.h"
#include "scenario/SceneRouting.h"

typedef struct ConstructionRouteActionsContext {
    const LandRouteFillContext *fill;
    const RouteWalkContext *walk;
    const ConstructionUndoContext *backup;
    uint8_t *cleared; /* Actual mutable 0x00AE8E7C grid, backup savedBytes[0]. */
    SceneRouting *routing;
    uint8_t *mapChanged; /* 0x00E38DCA. */
} ConstructionRouteActionsContext;

/* Whole00474F50/00475090, physical cdecl(preview,x1,y1,x2,y2), logical void.
 * Restore the existing terrain/cleared/image backup before checking sites.
 * Preview still performs the genuine route painting; only the later route
 * refresh/changed publication is skipped. All contexts share the same live
 * map, building pool, image layers, origin and routing scratch. The citizen
 * child requires real ferry providers when it visits active ferry records. */
void ConstructionPlaceRoadRoute(
    const ConstructionRouteActionsContext *,int32_t preview,
    int32_t x1,int32_t y1,int32_t x2,int32_t y2);
void ConstructionPlaceCanalRoute(
    const ConstructionRouteActionsContext *,int32_t preview,
    int32_t x1,int32_t y1,int32_t x2,int32_t y2);
