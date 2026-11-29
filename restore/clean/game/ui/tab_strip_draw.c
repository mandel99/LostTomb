/* Tab strip borders and stacked sprite column. */
#include "pharaoh/ui/tab_strip_draw.h"

void pharaoh_tab_strip_draw_tab(const PharaohTabStripContext *c, int32_t tab)
{
    pharaoh_info_layout_draw_border(c->layout, 0, *c->panel_x + tab * 120 - 40,
        *c->panel_y + 0x11e, 0x78, 0x42, *c->selected_tab == tab, *c->origin_x, *c->origin_y);
}

void pharaoh_tab_strip_draw_all(const PharaohTabStripContext *c)
{
    const int32_t gap = 5 - *c->tab_count_gap;
    if (gap >= 5 || gap > 0) return;
    for (int32_t tab = 1, offset = 0x78; offset < 0x1e1; ++tab, offset += 0x78)
        pharaoh_info_layout_draw_border(c->layout, 0, offset - 40 + *c->panel_x,
            *c->panel_y + 0x11e, 0x78, 0x42, *c->selected_tab == tab, *c->origin_x, *c->origin_y);
}

static int32_t image_height(const PharaohImageDrawContext *d, int32_t image)
{
    if (image >= *d->image_count) image = 0;
    return d->images[image].height;
}

void pharaoh_sprite_column_draw(const PharaohSpriteColumnContext *c, int32_t x, int32_t y,
    int32_t length, int32_t cap)
{
    int32_t row = y - image_height(c->drawing, *c->base_image);
    int32_t middle;
    (void)pharaoh_image_draw(c->drawing, *c->base_image, x, row);
    middle = *c->base_image + 1;
    for (int32_t n = length / 2 + length; n > 0; --n)
        (void)pharaoh_image_draw(c->drawing, middle, x + 15, --row);
    if (cap != 0) {
        const int32_t top = *c->base_image + 2;
        (void)pharaoh_image_draw(c->drawing, top, x - 2, row - image_height(c->drawing, top));
    }
}
