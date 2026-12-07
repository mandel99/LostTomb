#ifndef PHARAOH_EDITOR_ROUTE_REMOVE_POINT_LIVE_H
#define PHARAOH_EDITOR_ROUTE_REMOVE_POINT_LIVE_H
#include "pharaoh/editor/route_geometry.h"
#include "pharaoh/runtime/crt_heap_alloc.h"
typedef struct PharaohRouteRemoveContext {
    PharaohCrtHeapAllocContext *heap;
    const PharaohEmpireObjectRecord *objects;  /* 0x0077F748 */
    const PharaohSpriteImageRecord *images;    /* 0x010D69F8 */
    int32_t image_count;                       /* 0x0126517C */
} PharaohRouteRemoveContext;
/* Native writes only AL at return. Bind upper EAX in native adapter if needed. */
uint8_t pharaoh_editor_route_remove_point_live(const PharaohRouteRemoveContext *c,PharaohEditorRoute *route,int32_t point); /* 004DD930 */
#endif
