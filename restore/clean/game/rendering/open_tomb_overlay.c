#include "pharaoh/rendering/open_tomb_overlay.h"

static int32_t wrap_add(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left + (uint32_t)right);
}

static int32_t wrap_subtract(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left - (uint32_t)right);
}

/* Complete typed C translation of Pharaoh.exe 0x00432820. */
void pharaoh_map_draw_open_tomb_overlay_top(
    const PharaohOpenTombOverlayContext *context, int32_t x, int32_t y)
{
    int32_t image;
    const int32_t tile = *context->current_tile;

    if ((context->terrain[tile] & UINT32_C(0x20000002)) ==
        UINT32_C(0x20000002)) {
        image = *context->water_tile_image;
        *context->active_image = image;
        (void)pharaoh_image_draw_isometric_top(
            context->upper_sprite, image, x, y);
        return;
    }

    image = context->image_ids[tile];
    *context->active_image = image;
    switch (context->footprint_sizes[tile] & 0x0fu) {
    case 1:
        x = wrap_add(x, wrap_add(*context->tile_width, 1));
        y = wrap_subtract(y, *context->tile_height);
        break;
    case 2:
        x = wrap_add(x, wrap_add(*context->size2_x, 2));
        y = wrap_subtract(y, *context->size2_y);
        break;
    case 3:
        x = wrap_add(x, wrap_add(*context->size3_x, 3));
        y = wrap_subtract(y, *context->size3_y);
        break;
    case 4:
        x = wrap_add(x, wrap_add(*context->size4_x, 4));
        y = wrap_subtract(y, *context->size4_y);
        break;
    case 5:
        x = wrap_add(x, wrap_add(
            wrap_add(*context->size4_x, *context->tile_width), 5));
        y = wrap_subtract(
            wrap_subtract(y, *context->size4_y), *context->tile_height);
        break;
    default:
        break;
    }
    (void)pharaoh_image_draw_isometric_top(
        context->upper_sprite, image, x, y);
}
