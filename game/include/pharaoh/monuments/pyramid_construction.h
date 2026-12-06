#ifndef PHARAOH_MONUMENTS_PYRAMID_CONSTRUCTION_H
#define PHARAOH_MONUMENTS_PYRAMID_CONSTRUCTION_H

#include <stdint.h>

#include "pharaoh/building/allocation.h"
#include "pharaoh/building/construction_load.h"
#include "pharaoh/map/surface_tiles.h"
#include "pharaoh/monuments/progress_reports.h"
#include "pharaoh/monuments/pyramid_demolition.h"
#include "pharaoh/monuments/pyramid_frontier_sort.h"
#include "pharaoh/monuments/pyramid_images.h"
#include "pharaoh/scenario/scene_routing.h"

/* Native ramp table 0x005F3878: 48 entries of five DWORDs per size variant. */
typedef struct PharaohPyramidRampEntry {
    int32_t part;
    int32_t first_height, second_height;
    int32_t first_link, second_link;
} PharaohPyramidRampEntry;
_Static_assert(sizeof(PharaohPyramidRampEntry) == 0x14, "native ramp entry");

typedef struct PharaohPyramidConstructionContext {
    PharaohPyramidSummaryContext *summary;     /* buildings, style (5E4EF4), frontier, part counts */
    PharaohPyramidImageContext *images;
    const PharaohPyramidDemolitionContext *demolition;
    PharaohPyramidFrontierSortState *frontier_sort;
    PharaohMapSurfaceContext *surface;
    PharaohBuildingAllocationContext *allocation;
    PharaohConstructionLoadContext *construction;
    PharaohSceneRouting *routing;
    const uint32_t *current_player;            /* 0x00EAAC28 */
    const int32_t *view_orientation;           /* 0x00BCA2E0 */
    const int32_t *grid_start, *map_width, *map_height; /* 0x00BCA2D8/D0/D4 */
    uint32_t *terrain;                         /* 0x00AF598C, mapTerrainGrid */
    uint32_t *tile_images;                     /* 0x00B7482C, mapImageGrid */
    const uint8_t *tile_random;                /* 0x00ACF85C */
    const int32_t *ground_image_base;          /* 0x00F56B54 */
    const int32_t *complex_temple_by_variant;  /* 0x005F5D08, read by 0x004ECEA0 */
    const int32_t *variant_entry_offsets;      /* 0x005F5D08 */
    const int32_t *segment_blocked, *segment_kind; /* 0x00EAAE90/0x00EAAE8C */
    const int32_t *far_part_offsets;           /* 0x005F6B94 */
    const int32_t *stage_distance_mode;        /* 0x005F6B68 */
    const int32_t *corner_dx, *corner_dy;      /* 0x005F6BBC/0x005F6BCC, 4 each */
    const int32_t *corner_offsets;             /* 0x005F6BDC, 4 tile offsets */
    const uint8_t *step_flags;                 /* 0x005E68D8, [variant * 6 + row] */
    const int32_t *ramp_counts;                /* 0x00570070 */
    const PharaohPyramidRampEntry (*ramps)[48]; /* 0x005F3878, 960-byte rows read by 0x004EF200 */
} PharaohPyramidConstructionContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void pharaoh_pyramid_start_block_phase(PharaohPyramidConstructionContext *c, int32_t root);   /* 0x004EE5D0 */
void pharaoh_pyramid_check_site_prepared(PharaohPyramidConstructionContext *c, int32_t root); /* 0x004EE630 */
void pharaoh_pyramid_build_ramp(PharaohPyramidConstructionContext *c, int32_t part);          /* 0x004EF200 */
void pharaoh_pyramid_add_block(PharaohPyramidConstructionContext *c, int32_t part);           /* 0x004F31F0 */
uint8_t pharaoh_pyramid_find_level_tile(PharaohPyramidConstructionContext *c, int32_t root,
    int32_t *x, int32_t *y, uint8_t check_workers);                                         /* 0x004F3370 */
int32_t pharaoh_pyramid_level_tile(PharaohPyramidConstructionContext *c, int32_t x, int32_t y); /* 0x004F3690 */
uint8_t pharaoh_pyramid_level_one_tile(PharaohPyramidConstructionContext *c, int32_t root);   /* 0x004F3850 */
void pharaoh_pyramid_construction_tick(PharaohPyramidConstructionContext *c);                 /* 0x004F3890 */

#endif
