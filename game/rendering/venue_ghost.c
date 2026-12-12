/* Entertainment venue construction ghost. */
#include "pharaoh/rendering/venue_ghost.h"
#include "pharaoh/building/building_type_ids.h"

#include <stddef.h>

static int32_t orientation_index(int32_t orientation)
{
    switch (orientation) {
    case 0: return 0;
    case 2: return 1;
    case 4: return 2;
    case 6: return 3;
    default: return -1;
    }
}

static int32_t ground_image(const PharaohVenueGhostContext *c, int32_t kind, int32_t row, int32_t col)
{
    const int32_t o = orientation_index(*c->orientation);
    switch (kind) {
    case 0x1f: return (o < 0 ? 0 : c->layout_1f[o][col + row * 2]) + *c->base_1f;
    case 0x1e: return (o < 0 ? 0 : c->layout_1e[o][row * 3 + col]) + *c->base_1e;
    case 0x21: return (o < 0 ? 0 : c->layout_21[o][col + row * 4]) + *c->base_21;
    case 0xd1: return (o < 0 ? 0 : c->layout_d1[o][row * 5 + col]) + *c->base_d1;
    default: return *c->plaza_image;
    }
}

static void draw_both(const PharaohVenueGhostOperations *o, int32_t image, int32_t x, int32_t y)
{
    o->draw_image(o->user_data, image, x, y);
    o->draw_top(o->user_data, image, x, y);
}

void pharaoh_venue_ghost_draw(const PharaohVenueGhostContext *c,
    const PharaohVenueGhostOperations *o, int32_t kind)
{
    const int32_t x0 = *c->tile_x, y0 = *c->tile_y;
    const int32_t size = kind == BuildingBooth ? 2 : kind == BuildingBandstand ? 3 : kind == BuildingPavilion ? 4 : kind == BuildingFestivalSquare ? 5 : 1;
    const int has_stage = kind == BuildingBandstand || kind == BuildingBooth || kind == BuildingPavilion;
    const int has_booth = kind == BuildingBandstand || kind == BuildingPavilion;
    const int has_pavilion = kind == BuildingPavilion;
    int32_t pav_x = x0, pav_y = y0, booth_x = x0, booth_y = y0, stage_x = x0, stage_y = y0;
    int32_t booth_dir = 0, slot = 0;
    int blocked;

    if (o->site_valid(o->user_data, kind) != 0) {
        *c->draw_mask = 0x1fe3;
        *c->placement_ok = 1;
        blocked = 0;
    } else {
        *c->draw_mask = 0xf863;
        *c->placement_ok = 0;
        blocked = 1;
    }
    o->fill_road_grid(o->user_data, x0, y0, kind);
    if (has_pavilion) {
        slot = o->select_slot(o->user_data, x0, y0, &pav_x, &pav_y, kind, 0x21);
        if (slot == -1) {
            blocked = 1;
        }
    }
    if (has_booth) {
        booth_dir = o->select_slot(o->user_data, x0, y0, &booth_x, &booth_y, kind, 0x1e);
        if (booth_dir == -1) {
            blocked = 1;
        }
    }
    if (has_stage) {
        slot = o->select_slot(o->user_data, x0, y0, &stage_x, &stage_y, kind, 0x1f);
    }
    if (slot == -1) {
        blocked = 1;
    }
    for (int32_t row = 0, y = y0; row < size; ++row, ++y) {
        for (int32_t col = 0; col < size; ++col) {
            const int32_t x = x0 + col;
            int32_t px = 0, py = 0, first = 0, second = 0;
            o->tile_to_pixel(o->user_data, x, y, &px, &py);
            if (blocked) {
                o->draw_masked(o->user_data, *c->arrow_image, px, py, 0xfffff863u);
                continue;
            }
            if (has_stage && x == stage_x && y == stage_y) {
                draw_both(o, *c->stage_image, px, py);
                continue;
            }
            if (has_booth) {
                if (x == booth_x && y == booth_y) {
                    o->venue_images(o->user_data, booth_dir, &first, &second);
                    draw_both(o, first, px, py);
                    continue;
                }
                if (booth_dir != 0 ? (x == booth_x + 1 && y == booth_y)
                        : (x == booth_x && y == booth_y + 1)) {
                    o->venue_images(o->user_data, booth_dir, &first, &second);
                    draw_both(o, second, px, py);
                    continue;
                }
            }
            if (has_pavilion) {
                if (x == pav_x && y == pav_y) {
                    switch (*c->orientation) {
                    case 2: o->tile_to_pixel(o->user_data, x + 1, y, &px, &py); break;
                    case 4: o->tile_to_pixel(o->user_data, x + 1, y + 1, &px, &py); break;
                    case 6: o->tile_to_pixel(o->user_data, x, y + 1, &px, &py); break;
                    default: break;
                    }
                    draw_both(o, *c->pavilion_image, px, py);
                    continue;
                }
                if (x >= pav_x && y >= pav_y && x < pav_x + 2 && y < pav_y + 2) {
                    continue;
                }
            }
            o->draw_image(o->user_data, ground_image(c, kind, row, col), px, py);
        }
    }
    *c->draw_mask = 0;
    *c->placement_ok = blocked == 0;
}
