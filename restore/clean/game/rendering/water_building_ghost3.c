/* Size-3 water building construction preview. */
#include "pharaoh/rendering/water_building_ghost3.h"

void pharaoh_water_building_ghost3_draw(const PharaohWaterGhost3State *s, int32_t image_group)
{
    const PharaohEditorToolGhostContext *c = s->tool;
    int32_t px, py, result;

    pharaoh_city_view_tile_to_pixel(c->view->state, c->view->projection, c->view->map_bounds,
        *c->cursor_x, *c->cursor_y, &px, &py);
    py += *c->tile_height;
    result = s->orientation(s->user_data, *c->cursor_x, *c->cursor_y, 1);
    if (*s->treasury < -4999) {
        result = 999;
    } else if (result == 0) {
        const int32_t v = *s->variant;
        const int32_t image = c->image_groups[image_group].first_image +
            (v == 0 ? 0 : v == 1 ? 1 : v == 2 ? 2 : 3);
        const int32_t y = py - *c->tile_height;
        PharaohUpperSpriteDrawContext top = *c->upper;
        *c->tint = 0x1fe3;
        (void)pharaoh_image_draw(c->images, image, px, y);
        top.tint_mask = *c->tint;
        (void)pharaoh_image_draw_isometric_top(&top, image, px, y);
        *c->tint = 0;
        return;
    }
    for (int32_t i = 0; i < 9; ++i) {
        (void)pharaoh_image_draw_masked(c->images, *c->blocked_image, c->tile_offsets[i][0] + px,
            (c->tile_offsets[i][1] - *c->tile_height) + py,
            result == 0 ? 0x1fe3u : 0xfffff863u);
    }
}
