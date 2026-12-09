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

/* Writes the map's terrain back into its region of Pharaohmaps.bmp. */
typedef struct PharaohEditorRegionBitmapSaveOperations {
    void *user;
    void *(*allocate)(void *, uint32_t size);                             /* 0x00561B68 */
    int32_t (*load)(void *, const char *name, void *buffer, int32_t skip); /* 0x004CEB60 */
    void (*release)(void *, void *buffer);                                /* 0x00561BDC */
    void (*reverse_rows)(void *, void *bitmap);                           /* 0x004CEE00 */
    int32_t (*file_size)(void *, const char *name);                       /* 0x004CED50 */
    int32_t (*write_file)(void *, const char *name, const void *buffer, int32_t size); /* 0x004CED90 */
} PharaohEditorRegionBitmapSaveOperations;
typedef struct PharaohEditorRegionBitmapSave {
    void **bitmap_buffer;                             /* 0x00E94DD8 */
    uint32_t *bitmap_header_tail;                     /* 0x00E94DD4 */
    const PharaohEditorRegionMaskPosition *positions; /* 0x005E2950 */
    const int32_t *grid_width;                        /* 0x00BCA2D0 */
    const int32_t *grid_height;                       /* 0x00BCA2D4 */
    const int32_t *grid_start;                        /* 0x00BCA2D8 */
    const int32_t *grid_border_size;                  /* 0x00BCA2DC */
    const uint32_t *terrain;                          /* 0x00AF598C */
    const uint8_t *building_footprints;               /* 0x00B285CC */
    const char *file_name;                            /* 0x005E2AC4: "Pharaohmaps.bmp" */
    const PharaohEditorRegionBitmapSaveOperations *operations;
} PharaohEditorRegionBitmapSave;
void pharaoh_editor_region_bitmap_save_live(const PharaohEditorRegionBitmapSave *,int32_t); /* 0x004DE2C0 */
#endif
