#ifndef PHARAOH_RENDERING_OPEN_TOMB_OVERLAY_H
#define PHARAOH_RENDERING_OPEN_TOMB_OVERLAY_H

#include "pharaoh/rendering/upper_sprite_draw.h"

#include <stdint.h>

typedef struct PharaohOpenTombOverlayContext {
    const uint32_t *terrain;            /* 0x00AF598C */
    const int32_t *image_ids;           /* 0x00B7482C */
    const uint8_t *footprint_sizes;     /* 0x00B285CC */
    const int32_t *current_tile;        /* 0x0070E488 */
    const int32_t *water_tile_image;    /* 0x00F56D14 */
    int32_t *active_image;              /* 0x00D3B5C0 */
    const int32_t *tile_width;          /* 0x0070E45C */
    const int32_t *tile_height;         /* 0x0070E44C */
    const int32_t *size2_x;             /* 0x0070E458 */
    const int32_t *size2_y;             /* 0x0070E448 */
    const int32_t *size3_x;             /* 0x0070E454 */
    const int32_t *size3_y;             /* 0x0070E444 */
    const int32_t *size4_x;             /* 0x0070E450 */
    const int32_t *size4_y;             /* 0x0070E440 */
    const PharaohUpperSpriteDrawContext *upper_sprite; /* ImageCollection 0x00F55BB0 */
} PharaohOpenTombOverlayContext;

/* 0x00432820; reached only from the overlay top 0x00439F10, which 0x00430D30
   runs only for an overlay other than 51 without the alternate overlay. */
void pharaoh_map_draw_open_tomb_overlay_top(
    const PharaohOpenTombOverlayContext *context, int32_t x, int32_t y);

#endif
