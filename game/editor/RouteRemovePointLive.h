#pragma once
#include "editor/RouteGeometry.h"
#include "runtime/CrtHeapAlloc.h"
#include "commerce/EmpireQueries.h"
typedef struct RouteRemoveContext {
    CrtHeapAllocContext *heap;
    const EmpireObjectRecord *objects;  /* 0x0077F748 */
    const SpriteImageRecordContext *images;    /* 0x010D69F8 */
    int32_t imageCount;                       /* 0x0126517C */
} RouteRemoveContext;
/* Native writes only AL at return. Bind upper EAX in native adapter if needed. */
uint8_t EditorRouteRemovePointLive(const RouteRemoveContext *c,EmpireRoute *route,int32_t point); /* 004DD930 */
/* The spacing input's completion handler resamples the selected route. */
typedef struct RouteSpacingContext {
    CrtHeapAllocContext *heap;
    const EmpireObjectRecord *objects;  /* 0x0077F748 */
    const SpriteImageRecordContext *images;    /* 0x010D69F8 */
    int32_t imageCount;                       /* 0x0126517C */
    EmpireRoute *routes;                /* 0x00776FB0 */
    const int32_t *selectedRoute;             /* 0x005D2A30 */
    int32_t *routeEditActive;                /* 0x005D2A2C */
} RouteSpacingContext;
void EditorRouteApplySpacingLive(const RouteSpacingContext *c); /* 00407D40 */
