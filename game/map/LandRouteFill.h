#pragma once

#include "map/ConstructionRoutes.h"
#include "map/GridGeometry.h"
#include "building/BuildingTypeIds.h"

_Static_assert(sizeof(BuildingTypeRecord)==264 &&
    offsetof(BuildingTypeRecord,buildingType)==0x10,
    "native construction building stride and signed WORD type");

typedef struct LandRouteFillContext {
    const ConstructionRouteContext *route;
    const MapGridGeometry *geometry;
    const int32_t *worldX; /* 0x00BCA2E8 */
    const int32_t *worldY; /* 0x00BCA2EC */
} LandRouteFillContext;

/* Whole native0051BC60. Physical cdecl(unused,x,y,mode); the unused first
 * stack argument is never read. Full EAX0/1. The checked neighbor bounds
 * use signed absolute tile%228,tile/228, without subtracting mapOrigin.
 * Full native bordered grids and real building/flood objects are required. */
uint32_t MapConstructionCheckedDistances(
    const LandRouteFillContext *,int32_t x,int32_t y,int32_t mode);
