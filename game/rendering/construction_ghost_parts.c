/* Tile-mask previews: four checked squares and the sun temple footprint. */
#include "pharaoh/rendering/construction_ghost_parts.h"

_Static_assert(sizeof(PharaohGatehouseImagePart) == 16 && sizeof(PharaohMonumentImagePart) == 0x34,
    "native ghost square and sun temple part records");

enum { MASK_FREE = 0x1fe3, SUN_PARTS = 100, PART_DWORDS = 13 };

static void project(const PharaohGhostPartsContext *c, int32_t x, int32_t y,
    int32_t *px, int32_t *py)
{
    pharaoh_city_view_tile_to_pixel(c->view->state, c->view->projection, c->view->map_bounds,
        x, y, px, py);
}

/* 0x004C0040: each square is offset by (+0x0C, +0x08) for orientation 0,
   (+0x08, +0x0C) for 1, and not at all otherwise; its tiles are red (0xFFFFF863) where the
   floodplain check (when required) passes and the tile is blocked, else green. */
void pharaoh_ghost_draw_squares(const PharaohGhostPartsContext *c, int32_t x, int32_t y,
    int32_t orientation)
{
    for (int32_t i = 0; i < 4; ++i) {
        const PharaohGatehouseImagePart *q = &c->squares[i];
        int32_t sx = x, sy = y, px, py;

        if (orientation == 0) {
            sx = q->dx + x;
            sy = y + q->dy;
        } else if (orientation == 1) {
            sx = x + q->dy;
            sy = q->dx + y;
        }
        project(c, sx, sy, &px, &py);
        for (int32_t row = 0; row < q->size; ++row) {
            for (int32_t col = 0; col < q->size; ++col) {
                const int32_t tx = sx + row, ty = sy + col;
                uint32_t mask = MASK_FREE;
                project(c, tx, ty, &px, &py);
                if (((uint8_t)q->on_road == 0 ||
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
    /* 0x00541AE0 reads the rows from 0x00601DD8, the views from 0x00601DE0. */
    const int32_t *parts = (const int32_t *)(const void *)&c->sun_parts[0].size;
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

/* 0x004BFCD0: R toggles the cursor orientation; an invalid site falls back
   to the square check preview, otherwise the four gatehouse parts are drawn
   green in rotation order. */
void pharaoh_ghost_draw_gatehouse(const PharaohGhostPartsContext *c)
{
    int32_t status = pharaoh_city_god_with_status(c->god_statuses, 2);
    const int32_t x = *c->cursor_x, y = *c->cursor_y;
    int32_t terrain_group, rotation;

    if (status == -1) {
        status = pharaoh_city_god_with_status(c->god_statuses, 1);
        if (status == -1) {
            status = 0;
        }
    }
    terrain_group = c->terrain_image_groups[status];
    if ((uint16_t)c->async_key_state('R') == 0x8001u) {
        *c->cursor_orientation = *c->cursor_orientation != 1;
    }
    if (pharaoh_gatehouse_site_fits(c->surface, c->squares, x, y, *c->cursor_orientation) == 0) {
        *c->placement_blocked = 0;
        pharaoh_ghost_draw_squares(c, x, y, *c->cursor_orientation);
        return;
    }
    rotation = *c->view_orientation + *c->cursor_orientation;
    if (rotation >= 8) {
        rotation -= 8;
    }
    for (int32_t i = 0; i < 4; ++i) {
        const int32_t index = c->part_orders[rotation][i];
        const PharaohGatehouseImagePart *q = &c->squares[index];
        const int32_t frame = rotation == 0 || rotation == 3 || rotation == 4 || rotation == 7;
        int32_t tx = x, ty = y, group, image, px, py;
        PharaohUpperSpriteDrawContext top;

        if (*c->cursor_orientation == 0) {
            tx = q->dx + x;
            ty = q->dy + y;
        } else if (*c->cursor_orientation == 1) {
            tx = q->dy + x;
            ty = q->dx + y;
        }
        if (*c->view_orientation == 2) {
            tx += q->size - 1;
        } else if (*c->view_orientation == 4) {
            tx += q->size - 1;
            ty += q->size - 1;
        } else if (*c->view_orientation != 0) {
            ty += q->size - 1;
        }
        group = c->part_image_groups[i];
        if (group == 0x1ae) {
            group = terrain_group;
        }
        image = c->image_groups[group].first_image + frame;
        project(c, tx, ty, &px, &py);
        *c->tint = 0x1fe3;
        (void)pharaoh_image_draw(c->images, image, px, py);
        top = *c->upper;
        top.tint_mask = *c->tint;
        (void)pharaoh_image_draw_isometric_top(&top, image, px, py);
        *c->tint = 0;
    }
}
