/* Tile-mask previews: four checked squares and the sun temple footprint. */
#include "pharaoh/rendering/construction_ghost_parts.h"

_Static_assert(sizeof(PharaohGhostSquare) == 16 && sizeof(PharaohMonumentImagePart) == 0x34,
    "native ghost square and sun temple part records");

enum { MASK_FREE = 0x1fe3, SUN_PARTS = 100, PART_DWORDS = 13 };

static void project(const PharaohGhostPartsContext *c, int32_t x, int32_t y,
    int32_t *px, int32_t *py)
{
    pharaoh_city_view_tile_to_pixel(c->view->state, c->view->projection, c->view->map_bounds,
        x, y, px, py);
}

/* 0x004C0040: each square is offset by (dy, dx) for orientation 0, (dx, dy)
   for 1, and not at all otherwise; its tiles are red (0xFFFFF863) where the
   floodplain check (when required) passes and the tile is blocked, else green. */
void pharaoh_ghost_draw_squares(const PharaohGhostPartsContext *c, int32_t x, int32_t y,
    int32_t orientation)
{
    for (int32_t i = 0; i < 4; ++i) {
        const PharaohGhostSquare *q = &c->squares[i];
        int32_t sx = x, sy = y, px, py;

        if (orientation == 0) {
            sx = q->dy + x;
            sy = y + q->dx;
        } else if (orientation == 1) {
            sx = x + q->dx;
            sy = q->dy + y;
        }
        project(c, sx, sy, &px, &py);
        for (int32_t row = 0; row < q->size; ++row) {
            for (int32_t col = 0; col < q->size; ++col) {
                const int32_t tx = sx + row, ty = sy + col;
                uint32_t mask = MASK_FREE;
                project(c, tx, ty, &px, &py);
                if (((uint8_t)q->check_floodplain == 0 ||
                        pharaoh_map_empty_rectangle_fits(c->surface, tx, ty, 1, 1, 0x40, 0, 0) != 0) &&
                        pharaoh_map_empty_rectangle_fits(c->surface, tx, ty, 1, 1, -1, 0, 0) == 0) {
                    mask = 0xfffff863u;
                }
                (void)pharaoh_image_draw_masked(c->images, *c->ghost_image, px, py, mask);
            }
        }
    }
}

/* 0x00541C00: every sun temple part is drawn with the tile offsets of its
   footprint size; green when the site can be placed, else 0xF863. */
void pharaoh_ghost_draw_sun_temple(const PharaohGhostPartsContext *c)
{
    const uint32_t mask = pharaoh_sun_temple_can_place(c->placement, c->sun_parts,
        *c->cursor_cell) != 0 ? MASK_FREE : 0xf863u;
    const int32_t rotation = *c->view_orientation / 2;
    const int32_t *parts = (const int32_t *)(const void *)c->sun_parts;
    const int32_t step_x = *c->tile_width + 1, step_y = *c->tile_height;
    int32_t px, py;

    project(c, *c->cursor_x, *c->cursor_y, &px, &py);
    for (int32_t part = 0; part < SUN_PARTS; ++part) {
        const int32_t *p = parts + part * PART_DWORDS;
        const int32_t size = p[0];
        const int32_t count = c->offset_counts[size];
        int32_t x = p[3 + rotation] + px;
        int32_t y = *c->tile_height + py + p[7 + rotation];

        if (size > 1) {
            if (*c->view_orientation == 2) {
                x += (size - 1) * step_x;
                y -= (size - 1) * step_y;
            } else if (*c->view_orientation == 4) {
                y -= (size - 1) * step_y * 2;
            } else if (*c->view_orientation == 6) {
                x -= (size - 1) * step_x;
                y -= (size - 1) * step_y;
            }
        }
        for (int32_t i = 0; i < count; ++i) {
            (void)pharaoh_image_draw_masked(c->images, *c->ghost_image, c->tile_offsets[i][0] + x,
                (c->tile_offsets[i][1] - *c->tile_height) + y, mask);
        }
    }
}
