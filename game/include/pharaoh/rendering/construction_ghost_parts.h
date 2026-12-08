#ifndef PHARAOH_RENDERING_CONSTRUCTION_GHOST_PARTS_H
#define PHARAOH_RENDERING_CONSTRUCTION_GHOST_PARTS_H

#include <stdint.h>

#include "pharaoh/building/construction_site_checks.h"
#include "pharaoh/building/temple_images.h"
#include "pharaoh/rendering/city_building_ghost.h"
#include "pharaoh/rendering/upper_sprite_draw.h"
#include "pharaoh/religion/building_types.h"
#include "pharaoh/map/surface_tiles.h"
#include "pharaoh/rendering/image_draw.h"
#include "pharaoh/runtime/city_view.h"


typedef struct PharaohGhostPartsContext {
    const PharaohCityViewContext *view;     /* read by projection 004F0BA0 */
    PharaohImageDrawContext *images;        /* masked draw 0053F4F0, receiver F55BB0 */
    const int32_t *ghost_image;             /* 0x00F56BE4 */
    PharaohMapSurfaceContext *surface;      /* read by 0047C880 */
    const PharaohGatehouseImagePart *squares; /* 0x005DF810, 4 rows */
    /* sun temple preview */
    const PharaohMonumentPlacementContext *placement; /* read by 00541AE0 */
    const PharaohMonumentImagePart *sun_parts;        /* 0x00601DE0, 100 rows */
    const uint32_t *cursor_cell;            /* 0x00BCA300 */
    const int32_t *cursor_x, *cursor_y;     /* 0x00BCA304/0x00BCA308 */
    const int32_t *view_orientation;        /* 0x00BCA2E0 */
    const int32_t *tile_width, *tile_height; /* 0x0070E45C/0x0070E44C */
    const int32_t *offset_counts;           /* 0x005CFCD4, by footprint size */
    const int32_t (*tile_offsets)[2];       /* 0x005CFCF0 */
    /* gatehouse preview */
    const int16_t *god_statuses;            /* 004C53D0 input */
    const int32_t *terrain_image_groups;    /* 0x005DF778, by god status result */
    const int32_t *part_image_groups;       /* 0x005DF768, 4 rows (0x1AE = terrain) */
    const int32_t (*part_orders)[4];        /* 0x005DF78C, by rotation 0..7 */
    const PharaohGhostImageGroup *image_groups; /* 0x00F55BB4 */
    int32_t *cursor_orientation;            /* 0x00BC9714 */
    int32_t *placement_blocked;             /* 0x00605994 */
    uint16_t *tint;                         /* 0x0070E120 */
    const PharaohUpperSpriteDrawContext *upper; /* read by 0053F250 */
    int16_t (*async_key_state)(int32_t key);  /* GetAsyncKeyState, IAT 0x0056F1E4 */
} PharaohGhostPartsContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void pharaoh_ghost_draw_squares(const PharaohGhostPartsContext *c, int32_t x, int32_t y,
    int32_t orientation);                                               /* 0x004C0040 */
void pharaoh_ghost_draw_sun_temple(const PharaohGhostPartsContext *c);  /* 0x00541C00 */
void pharaoh_ghost_draw_gatehouse(const PharaohGhostPartsContext *c);   /* 0x004BFCD0 */

#endif
