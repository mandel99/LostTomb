#ifndef PHARAOH_MAP_SCENE_GRID_H
#define PHARAOH_MAP_SCENE_GRID_H

#include "pharaoh/map/grid_geometry.h"

/* The map diamond rows: x start/end relative to the diamond and the grid
   offset of each row's first tile. */
typedef struct PharaohMapGridInitializeContext {
    const int32_t *width;           /* 0x00BCA2D0 */
    const int32_t *height;          /* 0x00BCA2D4 */
    PharaohCityMapBounds *bounds;   /* 0x00BCA2E8 */
    int32_t *row_x_start;           /* 0x00BC9F24 */
    int32_t *row_x_end;             /* 0x00BC9B94 */
    int32_t *row_start_offset;      /* 0x00BC9804 */
} PharaohMapGridInitializeContext;

typedef struct PharaohMapTerrainRowsContext {
    uint32_t *terrain;              /* 0x00AF598C */
    const int32_t *row_count;       /* 0x00BCA2D4 */
    const int32_t *row_x_start;     /* 0x00BC9F24 */
    const int32_t *row_x_end;       /* 0x00BC9B94 */
    const int32_t *row_start_offset; /* 0x00BC9804 */
} PharaohMapTerrainRowsContext;

typedef struct PharaohMapGardenMarkContext {
    uint32_t *terrain;              /* 0x00AF598C */
    uint8_t *property_flags;        /* 0x00B285CC */
    uint8_t *overlay_values;        /* 0x00AE8E7C */
    const uint32_t *image_ids;      /* 0x00B7482C */
    const int32_t *first_garden_image; /* 0x00F565F4 */
    const int32_t *row_count;       /* 0x00BCA2D4 */
    const int32_t *row_x_start;     /* 0x00BC9F24 */
    const int32_t *row_x_end;       /* 0x00BC9B94 */
    const int32_t *row_start_offset; /* 0x00BC9804 */
} PharaohMapGardenMarkContext;

/* Native 0x0046F7B0. */
void pharaoh_map_grid_initialize(const PharaohMapGridInitializeContext *c);
/* Native 0x004771C0: shrub tiles (0x10) become trees (1). */
void pharaoh_map_terrain_shrub_to_tree(const PharaohMapTerrainRowsContext *c);
/* Native 0x00476750: tiles showing one of the eight garden images. */
void pharaoh_map_terrain_mark_gardens(const PharaohMapGardenMarkContext *c);

#endif
