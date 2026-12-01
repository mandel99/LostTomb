/* Water building construction preview. */
#include "pharaoh/rendering/water_lift_ghost.h"

void pharaoh_water_lift_ghost_draw(const PharaohWaterLiftGhostState *s,
    const PharaohWaterLiftGhostOperations *o, int32_t unused, int32_t mode)
{
    const PharaohEditorToolGhostContext *c = s->tool;
    const PharaohEditorToolImage *t = &c->tools[*c->tool];
    int32_t px, py, image, result;
    uint32_t mask;

    (void)unused;
    pharaoh_city_view_tile_to_pixel(c->view->state, c->view->projection, c->view->map_bounds,
        *c->cursor_x, *c->cursor_y, &px, &py);
    py += *c->tile_height;
    image = c->image_groups[t->image_group].first_image + t->image_offset;
    result = o->orientation(o->user_data, *c->cursor_x, *c->cursor_y, 1, mode);
    if (*s->treasury < -4999) {
        result = 999;
    } else if (result == 0) {
        PharaohUpperSpriteDrawContext top = *c->upper;
        const int32_t y = py - *c->tile_height;
        if (image < *s->lift_image_base || image > *s->lift_image_base + 0x0b) {
            image += *s->lift_variant;
        } else {
            *s->region_blocked = o->region_blocked(o->user_data, *c->cursor_x, *c->cursor_y, 2, 2,
                0x10000u);
            image = o->lift_image(o->user_data, *s->lift_variant, 0);
        }
        *c->tint = 0x1fe3;
        (void)pharaoh_image_draw(c->images, image, px, y);
        top.tint_mask = *c->tint;
        (void)pharaoh_image_draw_isometric_top(&top, image, px, y);
        *c->tint = 0;
        return;
    }
    mask = result == 0 ? 0x1fe3u : 0xfffff863u;
    for (int32_t i = 0; i < 4; ++i) {
        (void)pharaoh_image_draw_masked(c->images, *c->blocked_image, c->tile_offsets[i][0] + px,
            (c->tile_offsets[i][1] - *c->tile_height) + py, mask);
    }
}
