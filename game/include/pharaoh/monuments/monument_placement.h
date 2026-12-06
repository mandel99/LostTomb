#ifndef PHARAOH_MONUMENTS_MONUMENT_PLACEMENT_H
#define PHARAOH_MONUMENTS_MONUMENT_PLACEMENT_H

#include <stdint.h>

#include "pharaoh/building/construction_support.h"
#include "pharaoh/monuments/mausoleum_images.h"
#include "pharaoh/monuments/mausoleum_projection.h"
#include "pharaoh/monuments/pyramid_construction.h"
#include "pharaoh/monuments/tile_removal.h"

typedef struct PharaohPyramidEntryContext {
    PharaohPyramidConstructionContext *pyramid; /* buildings, style, allocation, add-to-map */
    PharaohMapBuildingUndo *undo;               /* 0x00485100 */
    const int32_t *diamond_x_min, *diamond_y_min; /* 0x00BCA2E8/0x00BCA2EC */
    const int32_t *entry_offsets;               /* 0x005700D4, by size variant */
    const int32_t *mastaba_entry_offsets;       /* 0x005700E8, pyramid style 5 */
    const int32_t *entry_size;                  /* 0x005D17A8 */
} PharaohPyramidEntryContext;

typedef struct PharaohMausoleumPlacementContext {
    PharaohBuildingTypeRecord *buildings;
    PharaohBuildingAllocationContext *allocation;
    PharaohConstructionSupportContext *support;  /* 0x004F4F80 */
    const PharaohMausoleumProjectionContext *projection; /* 0x004DED50 */
    PharaohMausoleumImageContext *images;        /* 0x004DFBB0 */
    PharaohMapBuildingUndo *undo;                /* 0x00485100 */
    const uint32_t *current_player;              /* 0x00EAAC28 */
    const int32_t *view_orientation;             /* 0x00BCA2E0 */
    const uint32_t *preview_rotation;            /* 0x00702798, WORD >> 13 */
    const int32_t *grid_start;                   /* 0x00BCA2D8 */
} PharaohMausoleumPlacementContext;

/* Native corner list of a size variant (0x005F6CD0, style 5: 0x005F6D58):
   `count` part offsets in 8-byte entries. */
typedef struct PharaohPyramidCornerList {
    const int32_t (*entries)[2];
    int32_t count;
} PharaohPyramidCornerList;

typedef struct PharaohPyramidPartsContext {
    PharaohPyramidEntryContext *entry;
    PharaohConstructionSupportContext *support;     /* 0x004F4F80 */
    const int32_t *variant;                         /* 0x005E6970 */
    const int32_t (*part_offsets)[2];               /* 0x0056F898, dx/dy per part */
    const int32_t (*mastaba_part_offsets)[2];       /* 0x0056FD18 */
    const PharaohPyramidCornerList *corner_lists;   /* 0x005F6CD0 */
    const PharaohPyramidCornerList *mastaba_corner_lists; /* 0x005F6D58 */
    const int32_t *farm_display_tile_offsets;       /* footprint stamp 0x004EE6C0 */
    uint32_t *terrain;
    int16_t *building_ids;
    int32_t *mark_cursor;                           /* 0x00BC9768 */
} PharaohPyramidPartsContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void pharaoh_pyramid_mark_corners(PharaohPyramidPartsContext *c, int32_t root);           /* 0x004F3C90 */
void pharaoh_pyramid_create_parts(PharaohPyramidPartsContext *c, uint32_t owner, int32_t x,
    int32_t y, int32_t unused, int32_t root);                                                 /* 0x004EE780 */
void pharaoh_pyramid_create_entry_tile(PharaohPyramidEntryContext *c, int32_t building_id); /* 0x004F5F10 */
void pharaoh_mausoleum_place(PharaohMausoleumPlacementContext *c, int32_t x, int32_t y,
    int32_t building_id, uint8_t preview);                                                   /* 0x004DF9D0 */

#endif
