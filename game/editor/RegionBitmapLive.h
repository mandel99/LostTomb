#pragma once
#include "runtime/GameDataLoading.h"
#include "runtime/CrtHeapAlloc.h"
#include "editor/MapReset.h"
#include "map/SurfaceTiles.h"
#include "map/GridReset.h"
typedef struct EditorRegionBitmapLive {
    const uint8_t *regionRecords; /* 0x005E1E28, stride 0x54 */
    uint8_t *mapInfo; /* 0x00BCA2B8, 0x54 bytes */
    void **bitmapBuffer; /* 0x00E94DD8 */
    uint32_t *bitmapHeaderTail; /* 0x00E94DD4 */
    const GameDataLoadContext *files;
    CrtHeapAllocContext *heap;
    CrtSmallHeapFreeContext *heapFree;
    const MapGridResetContext *gridReset;
    EditorRegionMaskState *mask;
    MapSurfaceContext *surface;
    void *user;
    void (*decodeBitmap)(void *,void *); /* 0x004CEE00 */
} EditorRegionBitmapLive;
void EditorRegionBitmapLoadLive(const EditorRegionBitmapLive *,int32_t); /* 0x004DE160 */

/* Writes the map's terrain back into its region of Pharaohmaps.bmp. */
typedef struct EditorRegionBitmapSaveOperations {
    void *user;
    void *(*allocate)(void *, uint32_t size);                             /* 0x00561B68 */
    int32_t (*load)(void *, const char *name, void *buffer, int32_t skip); /* 0x004CEB60 */
    void (*release)(void *, void *buffer);                                /* 0x00561BDC */
    void (*reverseRows)(void *, void *bitmap);                           /* 0x004CEE00 */
    int32_t (*fileSize)(void *, const char *name);                       /* 0x004CED50 */
    int32_t (*writeFile)(void *, const char *name, const void *buffer, int32_t size); /* 0x004CED90 */
} EditorRegionBitmapSaveOperations;
typedef struct EditorRegionBitmapSave {
    void **bitmapBuffer;                             /* 0x00E94DD8 */
    uint32_t *bitmapHeaderTail;                     /* 0x00E94DD4 */
    const EditorRegionMaskPosition *positions; /* 0x005E2950 */
    const int32_t *gridWidth;                        /* 0x00BCA2D0 */
    const int32_t *gridHeight;                       /* 0x00BCA2D4 */
    const int32_t *gridStart;                        /* 0x00BCA2D8 */
    const int32_t *gridBorderSize;                  /* 0x00BCA2DC */
    const uint32_t *terrain;                          /* 0x00AF598C */
    const uint8_t *buildingFootprints;               /* 0x00B285CC */
    const char *fileName;                            /* 0x005E2AC4: "Pharaohmaps.bmp" */
    const EditorRegionBitmapSaveOperations *operations;
} EditorRegionBitmapSave;
void EditorRegionBitmapSaveLive(const EditorRegionBitmapSave *,int32_t); /* 0x004DE2C0 */
