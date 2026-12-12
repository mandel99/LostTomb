/* Overlay column sprites: base, top and stacked middle pieces. */
#include "pharaoh/rendering/overlay_column_draw.h"

#include <string.h>

#include "pharaoh/core/percentage_scale.h"
#include "pharaoh/assets/sprite_libraries.h"
#include <stddef.h>

/* The native addresses the sprite image records (0x010D69F8) through the
   +8 cell of record 0: 0x010D6A0C/0x010D6A0E are the width and height. */
static const PharaohSpriteImageRecord *image_record(const uint8_t *image_records, int32_t record)
{
    return (const PharaohSpriteImageRecord *)(const void *)
        (image_records - offsetof(PharaohSpriteImageRecord, isometric_top_bytes)) + record;
}

static void draw(const PharaohOverlayColumnDrawContext *c, int32_t image, int32_t x, int32_t y)
{
    (void)pharaoh_image_draw(c->images, image, x, y);
}

/* 0x004361A0: height is capped at 10; style 2 uses colour offset 12, other
   non-zero styles 9/6/3/0 by height (>= 9, 7, 5). */
void pharaoh_overlay_column_draw(const PharaohOverlayColumnDrawContext *c, int32_t height,
    int32_t x, int32_t y, int32_t style)
{
    const int32_t h = height > 10 ? 10 : height;
    int32_t offset = 0, image, record;
    int16_t top_height;

    if (style == 2) {
        offset = 0x0c;
    } else if (style != 0) {
        offset = h >= 9 ? 9 : h >= 7 ? 6 : h >= 5 ? 3 : 0;
    }
    image = *c->column_image_base + offset;
    record = image < *c->image_count ? image : 0;
    top_height = image_record(c->image_records, record)->height;
    if (h == 0) {
        *c->active_image = image + 2;
        draw(c, image + 2, x + 9, y - 8);
        return;
    }
    if (h == 1) {
        draw(c, image + 2, x + 9, y - 8);
        draw(c, image, x + 5, y - top_height + 5);
        return;
    }
    draw(c, image + 2, x + 9, y - 8);
    draw(c, image, x + 5, y - h * 10 - top_height + 0x0f);
    *c->active_image = *c->column_image_base + offset + 1;
    for (int32_t i = h - 1, py = y - 5; i > 0; --i, py -= 10) {
        draw(c, *c->active_image, x + 0x11, py);
    }
}

/* 0x00436180 */
void pharaoh_overlay_column_draw_outlined(const PharaohOverlayColumnDrawContext *c,
    int32_t height, int32_t x, int32_t y, int32_t style)
{
    pharaoh_overlay_column_draw(c, height, x, y, style);
}

/* 0x00436140: non-house buildings show houses covered out of 300. */
void pharaoh_overlay_coverage_column_draw(const PharaohOverlayColumnDrawContext *c,
    int32_t building_id, int32_t x, int32_t y)
{
    const PharaohBuildingTypeRecord *b = &c->buildings[building_id];

    if (b->house_size == 0) {
        pharaoh_overlay_column_draw(c, pharaoh_scale_value_to_percent(b->houses_covered, 300).value,
            x, y, 0);
    }
}
