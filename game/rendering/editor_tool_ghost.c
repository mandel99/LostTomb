/* Map editor tool cursor preview. */
#include "pharaoh/rendering/editor_tool_ghost.h"

#include "pharaoh/core/static_objects.h"

_Static_assert(sizeof(PharaohEditorToolImage) == 0x14, "native editor tool stride");

void pharaoh_editor_tool_ghost_draw(const PharaohEditorToolGhostContext *c)
{
    const PharaohEditorToolImage *t = &c->tools[*c->tool];
    int32_t px, py;

    pharaoh_city_view_tile_to_pixel(c->view->state, c->view->projection, c->view->map_bounds,
        *c->cursor_x, *c->cursor_y, &px, &py);
    py += *c->tile_height;
    if (pharaoh_native_return_zero_0047d350() == 0) {
        const int32_t image = c->image_groups[t->image_group].first_image + t->image_offset +
            *c->variant;
        PharaohUpperSpriteDrawContext top = *c->upper;
        const int32_t y = py - *c->tile_height;
        *c->tint = 0x1fe3;
        (void)pharaoh_image_draw(c->images, image, px, y);
        top.tint_mask = *c->tint;
        (void)pharaoh_image_draw_isometric_top(&top, image, px, y);
        *c->tint = 0;
        return;
    }
    for (int32_t i = 0; i < 4; ++i) {
        (void)pharaoh_image_draw_masked(c->images, *c->blocked_image, c->tile_offsets[i][0] + px,
            (c->tile_offsets[i][1] - *c->tile_height) + py, 0xfffff863u);
    }
}
