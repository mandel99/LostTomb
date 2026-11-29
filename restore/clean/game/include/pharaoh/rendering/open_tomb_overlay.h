#ifndef PHARAOH_RENDERING_OPEN_TOMB_OVERLAY_H
#define PHARAOH_RENDERING_OPEN_TOMB_OVERLAY_H

#include "pharaoh/rendering/upper_sprite_draw.h"

#include <stdint.h>

typedef struct PharaohOpenTombOverlayContext {
    const uint32_t *terrain;
    const int32_t *image_ids;
    const uint8_t *footprint_sizes;
    int32_t current_tile;
    int32_t water_tile_image;
    int32_t *active_image;
    int32_t tile_width;
    int32_t tile_height;
    int32_t size2_x;
    int32_t size2_y;
    int32_t size3_x;
    int32_t size3_y;
    int32_t size4_x;
    int32_t size4_y;
    const PharaohUpperSpriteDrawContext *upper_sprite;
} PharaohOpenTombOverlayContext;

void pharaoh_map_draw_open_tomb_overlay_top(
    const PharaohOpenTombOverlayContext *context, int32_t x, int32_t y);

#endif
