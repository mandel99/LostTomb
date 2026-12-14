#pragma once

#include <stdint.h>

#include "scenario/SavedGameInitialize.h"
#include "scenario/ScenarioMetadata.h"


typedef struct EditorMapSize {
    int32_t width;
    int32_t height;
    int32_t gridWidth;
    int32_t gridHeight;
} EditorMapSize;

typedef struct EditorRegionMaskPosition {
    int32_t x;
    int32_t y;
} EditorRegionMaskPosition;

/* Live view of the loaded region bitmap and the map grid globals. */
typedef struct EditorRegionMaskState {
    void *const *bitmapBuffer;                       /* 0x00E94DD8 */
    const uint32_t *bitmapHeaderTail;               /* 0x00E94DD4, pixel offset */
    const EditorRegionMaskPosition *positions; /* 0x005E2950 */
    const int32_t *gridWidth;                        /* 0x00BCA2D0 */
    const int32_t *gridHeight;                       /* 0x00BCA2D4 */
    const int32_t *gridStart;                        /* 0x00BCA2D8 */
    const int32_t *gridBorderSize;                  /* 0x00BCA2DC */
    uint32_t *terrain;                                /* 0x00AF598C */
    uint8_t *buildingFootprints;                     /* 0x00B285CC */
} EditorRegionMaskState;

typedef struct EditorMapGrid {
    const int32_t *height;      /* 0x00BCA2D4 */
    const int32_t *rowLeft;    /* 0x00BC9F24 */
    const int32_t *rowRight;   /* 0x00BC9B94 */
    const int32_t *rowOffsets; /* 0x00BC9804 */
    int32_t *images;            /* 0x00B7482C */
} EditorMapGrid;

typedef struct EditorMapResetState {
    const EditorMapSize *sizes;
    ScenarioMetadata *metadata;              /* 0x007848D8 */
    SavedGameGeometry *geometry;             /* 0x00BCA2D0 */
    EditorMapGrid grid;
    const int32_t *orientation;                     /* 0x00E94E04 */
    int32_t *cameraX;                              /* 0x00BCA2BC */
    int32_t *cameraY;                              /* 0x00BCA2C0 */
    int32_t *mapViewOrientation;                  /* 0x00BCA2E0 */
    void (*prepareRows)(void *userData);
    void (*prepareOffsets)(void *userData);
    void (*setupMap)(void *userData, int32_t orientation,
        int32_t mode); /* 0x00430530 */
    void (*connectMap)(void *userData, int32_t left, int32_t top,
        int32_t right, int32_t bottom, int32_t first, int32_t second);
    void (*refreshTerrain)(void *userData);
    void (*refreshRegions)(void *userData);
    void (*refreshEditor)(void *userData);
    void (*refreshImages)(void *userData);
    void (*refreshEdges)(void *userData);
    void (*refreshFinal)(void *userData);
    void *userData;
} EditorMapResetState;

void EditorRecordPoolClear(void *records, int32_t *count);
void EditorMapFillDefault(EditorMapGrid *grid);
void EditorApplyRegionMask(
    EditorRegionMaskState *state, int32_t maskIndex);
void EditorMapReset(EditorMapResetState *state,
    int32_t sizeIndex);
