#ifndef PHARAOH_EDITOR_REGION_BITMAP_LIVE_H
#define PHARAOH_EDITOR_REGION_BITMAP_LIVE_H
#include "pharaoh/runtime/game_data_loading.h"
#include "pharaoh/runtime/crt_heap_alloc.h"
#include "pharaoh/editor/map_reset.h"
#include "pharaoh/map/surface_tiles.h"
#include "pharaoh/map/grid_reset.h"
typedef struct PharaohEditorRegionBitmapLive {
    const uint8_t *region_records; /* 0x005E1E28, stride 0x54 */
    uint8_t *map_info; /* 0x00BCA2B8, 0x54 bytes */
    void **bitmap_buffer; /* 0x00E94DD8 */
    uint32_t *bitmap_header_tail; /* 0x00E94DD4 */
    const PharaohGameDataLoadContext *files;
    PharaohCrtHeapAllocContext *heap;
    PharaohCrtSmallHeapFreeContext *heap_free;
    const PharaohMapGridResetContext *grid_reset;
    PharaohEditorRegionMaskState *mask;
    PharaohMapSurfaceContext *surface;
    void *user;
    void (*decode_bitmap)(void *,void *); /* 0x004CEE00 */
} PharaohEditorRegionBitmapLive;
void pharaoh_editor_region_bitmap_load_live(const PharaohEditorRegionBitmapLive *,int32_t); /* 0x004DE160 */
#endif
