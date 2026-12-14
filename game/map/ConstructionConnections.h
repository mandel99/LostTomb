#pragma once
#include "building/ConstructionUndo.h"
#include "building/ModelTypes.h"
#include "map/ConstructionFootprint.h"
#include "map/RouteWalk.h"
#include "map/FerryRouting.h"

typedef struct ConstructionConnectionContext {
    ConstructionFootprintContext *footprint;
    const ConstructionUndoContext *backup;
    const ConstructionRouteContext *routes;
    const RouteWalkContext *walk;
    const BuildingModelRecord *models; /* 0x00705EA4 */
    const MapTileAreaOffset (*footprints)[6]; /* 0x005CC8C0 */
    const int32_t (*endpoints)[2]; /* 0x005DC188, 4 pairs */
    uint8_t *cleared; /* 0x00AE8E7C */
    const uint32_t *dragStarted; /* 0x006059E4 */
    int32_t *startStatus; /* 0x00BC970C */
    int32_t *endStatus; /* 0x00BC9708 */
    uint32_t *deltaX; /* 0x00D3B4FC */
    uint32_t *deltaY; /* 0x00D3B4F8 */
    uint32_t *previewCost; /* 0x00BC9724 */
} ConstructionConnectionContext;

/* Whole0047CA50 and0047EDA0. Borrow the actual EED760 distance grid,
 * Native lookup tables and common backup/surface/cost/count state. */
void ConstructionClearRouteFootprint(
    const ConstructionConnectionContext *,uint32_t mode,
    int32_t x,int32_t y,int32_t width,int32_t height);
uint32_t ConstructionPlanConnection(
    const ConstructionConnectionContext *,uint32_t preview,
    int32_t x1,int32_t y1,int32_t x2,int32_t y2);

typedef struct FerryRouteQueryContext {
    FerryMapContext *map;
    const int32_t *ferryState; /* 0x00BCA310 */
    const int32_t *radius; /* 0x00BC96E4 */
} FerryRouteQueryContext;

/* Whole00486A30. Count is written only after both genuine shore queries
 * succeed. Native orientation/radius and common scratch stay live. */
uint32_t ConstructionFerryRouteIsValid(
    const FerryRouteQueryContext *,int32_t x1,int32_t y1,
    int32_t x2,int32_t y2,uint32_t layout,int32_t orientation,
    int32_t wantedOrientation,uint32_t *path,int32_t *count);
