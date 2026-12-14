#pragma once

#include "map/GridGeometry.h"

/* The map diamond rows: x start/end relative to the diamond and the grid
   offset of each row's first tile. */
typedef struct MapGridInitializeContext {
    const int32_t *width;           /* 0x00BCA2D0 */
    const int32_t *height;          /* 0x00BCA2D4 */
    CityMapBounds *bounds;   /* 0x00BCA2E8 */
    int32_t *rowXStart;           /* 0x00BC9F24 */
    int32_t *rowXEnd;             /* 0x00BC9B94 */
    int32_t *rowStartOffset;      /* 0x00BC9804 */
} MapGridInitializeContext;

typedef struct MapTerrainRowsContext {
    uint32_t *terrain;              /* 0x00AF598C */
    const int32_t *rowCount;       /* 0x00BCA2D4 */
    const int32_t *rowXStart;     /* 0x00BC9F24 */
    const int32_t *rowXEnd;       /* 0x00BC9B94 */
    const int32_t *rowStartOffset; /* 0x00BC9804 */
} MapTerrainRowsContext;

typedef struct MapGardenMarkContext {
    uint32_t *terrain;              /* 0x00AF598C */
    uint8_t *propertyFlags;        /* 0x00B285CC */
    uint8_t *overlayValues;        /* 0x00AE8E7C */
    const uint32_t *imageIds;      /* 0x00B7482C */
    const int32_t *firstGardenImage; /* 0x00F565F4 */
    const int32_t *rowCount;       /* 0x00BCA2D4 */
    const int32_t *rowXStart;     /* 0x00BC9F24 */
    const int32_t *rowXEnd;       /* 0x00BC9B94 */
    const int32_t *rowStartOffset; /* 0x00BC9804 */
} MapGardenMarkContext;

/* Native 0x0046F7B0. */
void MapGridInitialize(const MapGridInitializeContext *c);
/* Native 0x004771C0: shrub tiles (0x10) become trees (1). */
void MapTerrainShrubToTree(const MapTerrainRowsContext *c);
/* Native 0x00476750: tiles showing one of the eight garden images. */
void MapTerrainMarkGardens(const MapGardenMarkContext *c);
