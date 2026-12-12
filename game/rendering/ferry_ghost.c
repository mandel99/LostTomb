/* Ferry landing placement ghost. */
#include "pharaoh/rendering/ferry_ghost.h"

#include <stddef.h>
#include <string.h>
#include "pharaoh/building/type_queries.h"

#include "pharaoh/runtime/city_view.h"

static const PharaohBuildingTypeRecord *building_at(const PharaohFerryGhostContext *c, int32_t id)
{
    return (const PharaohBuildingTypeRecord *)(const void *)c->buildings + id;
}

uint8_t pharaoh_ferry_ghost_scan(const PharaohFerryGhostContext *c,
    const PharaohFerryGhostOperations *o, int32_t direction, int32_t x, int32_t y,
    int32_t pixel_x, int32_t pixel_y, int32_t range)
{
    const int32_t rows = range * 2;
    const int32_t origin = x + y * 0xe4 + *c->map_grid_start;
    const int32_t facing = (direction + 4) % 8;
    int32_t half = 0, path_count = 0;
    /* Native frame slots: kept across tiles until the projection writes them. */
    int32_t gx = 0, gy = 0;
    uint8_t drawn = 0;

    for (int32_t i = 0, back = 0; i <= rows; ++i, --back) {
        for (int32_t j = -half, k = half; j <= half; ++j, --k) {
            int32_t dx, dy, tx, ty, tile, water, shore, px = pixel_x, py = pixel_y;

            switch (direction) {
            case 0: dx = j; dy = back; break;
            case 2: dx = i; dy = k; break;
            case 4: dx = k; dy = i; break;
            default: dx = back; dy = j; break;
            }
            tx = dx + x;
            ty = dy + y;
            o->tile_to_pixel(o->user_data, tx, ty, &px, &py);
            tile = *c->map_grid_start + ty * 0xe4 + dx + x;
            water = o->water_orientation(o->user_data, tx, ty, 1, 0);
            if (o->is_landing(o->user_data, tile) != 0
                    && building_at(c, c->building_ids[tile])->linked_ferry_building_id == -1
                    && tile != origin && c->building_ids[tile] != c->building_ids[origin]) {
                int32_t image;
                o->tile_to_pixel(o->user_data, tx, ty, &gx, &gy);
                *c->draw_mask = 0x1fe3;
                image = c->image_groups[*c->ghost_group][1] + *c->ghost_offset
                    + pharaoh_city_view_relative_direction(facing, *c->view_orientation);
                o->draw_image(o->user_data, image, gx, gy);
                o->draw_top(o->user_data, image, gx, gy);
                *c->draw_mask = 0;
                drawn = 1;
            }
            shore = (int32_t)(o->shore_pattern(o->user_data, tx, ty, 0) * 2u);
            if (shore == facing && water == 0
                    && o->route_valid(o->user_data, tx, ty, x, y, 2, shore, facing, NULL,
                        &path_count) != 0) {
                for (int32_t a = 0; a < 4; ++a) {
                    o->draw_masked(o->user_data, *c->arrow_image, c->arrow_offsets[a][0] + px,
                        c->arrow_offsets[a][1] + py, 0x1fe3);
                }
                drawn = 1;
            }
        }
        if (++half > 5) {
            half = 5;
        }
    }
    return drawn;
}

static int32_t ghost_image(const PharaohFerryGhostContext *c, int32_t direction)
{
    return c->image_groups[*c->ghost_group][1] + *c->ghost_offset
        + pharaoh_city_view_relative_direction(direction, *c->view_orientation);
}

static void draw_ghost(const PharaohFerryGhostContext *c, const PharaohFerryGhostOperations *o,
    int32_t direction, int32_t x, int32_t y)
{
    int32_t image;

    *c->draw_mask = 0x1fe3;
    image = ghost_image(c, direction);
    o->draw_image(o->user_data, image, x, y);
    o->draw_top(o->user_data, image, x, y);
    *c->draw_mask = 0;
}

static void draw_blocked(const PharaohFerryGhostContext *c, const PharaohFerryGhostOperations *o,
    int32_t px, int32_t py)
{
    *c->route_ok = 0;
    for (int32_t a = 0; a < 4; ++a) {
        o->draw_masked(o->user_data, *c->arrow_image, c->arrow_offsets[a][0] + px,
            c->arrow_offsets[a][1] + py, 0xfffff863u);
    }
}

static int free_landing(const PharaohFerryGhostContext *c, const PharaohFerryGhostOperations *o,
    int32_t tile)
{
    /* The native loads the tile's building (0x00B4E6FC) before 0x00486CF0. */
    const int32_t building = c->building_ids[tile];

    return o->is_landing(o->user_data, tile) != 0
        && building_at(c, building)->linked_ferry_building_id == -1;
}

void pharaoh_ferry_ghost_draw(const PharaohFerryGhostContext *c,
    const PharaohFerryGhostOperations *o)
{
    const int32_t x = *c->tile_x, y = *c->tile_y;
    int32_t px = 0, py = 0;

    *c->route_ok = 0;
    o->tile_to_pixel(o->user_data, x, y, &px, &py);
    if (*c->second_landing == 0) {
        int32_t direction = *c->direction, water;
        uint8_t ghost = 0;

        o->prepare_first_landing(o->user_data, x, y, 0);
        if (direction < 0) {
            direction += 8;
        }
        *c->pending_route = 0;
        water = o->water_orientation(o->user_data, x, y, 1, 0);
        if (free_landing(c, o, *c->tile)) {
            ghost = 1;
            (void)pharaoh_ferry_ghost_scan(c, o, direction, x, y, px, py, *c->range);
            draw_ghost(c, o, direction, px, py);
        }
        if (water == 0 && pharaoh_ferry_ghost_scan(c, o, direction, x, y, px, py, *c->range) != 0) {
            *c->route_ok = 1;
            o->mark_route(o->user_data, 0, 0);
            *c->draw_mask = 0;
            return;
        }
        if (ghost == 0) {
            draw_blocked(c, o, px, py);
        }
        return;
    } else {
        int32_t path[0xfa];
        int32_t count = 0, bpx = 0, bpy = 0;
        const int32_t first = *c->first_building;
        const PharaohBuildingTypeRecord *b = building_at(c, first);
        const int32_t shore = (int32_t)(o->shore_pattern(o->user_data, x, y, 0) * 2u);
        const uint32_t layout = b->size;
        int16_t bx, by;
        int32_t facing;

        memset(path, 0xff, sizeof path);
        bx = b->x;
        by = b->y;
        facing = b->industry_orientation * 2;
        if (o->is_landing(o->user_data, *c->tile) != 0 && c->building_ids[*c->tile] != first
                && building_at(c, c->building_ids[*c->tile])->linked_ferry_building_id == -1) {
            draw_ghost(c, o, shore, px, py);
            return;
        }
        o->tile_to_pixel(o->user_data, bx, by, &bpx, &bpy);
        (void)pharaoh_ferry_ghost_scan(c, o, facing, bx, by, bpx, bpy, *c->range);
        if (o->route_valid(o->user_data, x, y, bx, by, layout, shore, (facing + 4) % 8,
                (uint32_t *)path, &count) == 1) {
            *c->route_ok = 1;
            o->mark_route(o->user_data, 0, 0);
            return;
        }
        draw_blocked(c, o, px, py);
    }
}
