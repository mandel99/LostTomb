/* Three-part building construction ghost. */
#include "pharaoh/rendering/triple_building_ghost.h"
#include "pharaoh/map/terrain_flags.h"

#include <stddef.h>
#include <string.h>
#include "pharaoh/scenario/player_record.h"

#define MASK_OK 0x1fe3u
#define MASK_RED 0xfffff863u

static int occupied(const PharaohTripleGhostContext *c, const PharaohTripleGhostOperations *o,
    int32_t t)
{
    const uint32_t terrain = c->terrain[t];
    return o->outside_map(o->user_data, t % 0xe4, t / 0xe4, 3) != 0 || (terrain & TerrainMaskNotClear) != 0;
}

static void draw_both(const PharaohTripleGhostOperations *o, int32_t image, int32_t x, int32_t y)
{
    o->draw_image(o->user_data, image, x, y);
    o->draw_top(o->user_data, image, x, y);
}

static void markers(const PharaohTripleGhostContext *c, const PharaohTripleGhostOperations *o,
    int32_t origin, int32_t o2, int32_t x, int32_t base_y, int red)
{
    for (int32_t i = 0; i < *c->part_size; ++i) {
        const int32_t t = origin + c->tile_offsets[o2][i];
        const uint32_t mask = occupied(c, o, t) || red ? MASK_RED : MASK_OK;
        o->draw_masked(o->user_data, *c->arrow_image, c->pixel_offsets[i][0] + x,
            c->pixel_offsets[i][1] - *c->tile_height3 + base_y, mask);
    }
}

void pharaoh_triple_building_ghost_draw(const PharaohTripleGhostContext *c,
    const PharaohTripleGhostOperations *o)
{
    const PharaohScenarioPlayerRuntime *p = (const PharaohScenarioPlayerRuntime *)(const void *)c->players + *c->current_player;
    const int32_t o2 = *c->orientation / 2;
    const int32_t tw2 = *c->tile_width2, th2 = *c->tile_height2;
    const int32_t tw3 = *c->tile_width3, th3 = *c->tile_height3;
    const int32_t origins[3] = {
        *c->tile, c->second_offset[o2] + *c->tile, c->third_offset[o2] + *c->tile
    };
    int32_t px = 0, py = 0, low, red = 0, blocked = 0, treasury;
    int16_t busy;

    o->tile_to_pixel(o->user_data, *c->tile_x, *c->tile_y, &px, &py);
    low = py + th3;
    busy = p->sphinx_stage;
    treasury = p->treasury;
    if (busy != 0) {
        red = blocked = 1;
    }
    if (treasury < -4999) {
        red = blocked = 1;
    }
    for (int32_t part = 0; part < 3; ++part) {
        for (int32_t i = 0; i < *c->part_size; ++i) {
            if (occupied(c, o, origins[part] + c->tile_offsets[o2][i])) {
                blocked = 1;
            }
        }
    }
    if (blocked) {
        markers(c, o, origins[0], o2, px, low, red);
        markers(c, o, origins[1], o2,
            c->tiles_a[o2][0] * tw3 + c->step_a[o2][0] * tw2 + c->extra_a[o2] + px,
            c->tiles_a[o2][1] * th3 + low + c->step_a[o2][1] * th2, red);
        markers(c, o, origins[2], o2,
            c->tiles_b[o2][0] * tw3 + c->step_b[o2][0] * tw2 + c->extra_b[o2] + px,
            c->tiles_b[o2][1] * th3 + low + c->step_b[o2][1] * th2, red);
        return;
    }
    *c->draw_mask = (uint16_t)MASK_OK;
    {
        int32_t x1, y1, x2, y2, x3, y3, last;
        if (o2 == 0 || o2 == 2) {
            const int32_t first = o2 == 0 ? *c->image_a : *c->image_c;
            last = (o2 == 0 ? *c->image_c : *c->image_a) + 1;
            x1 = px;
            y1 = low - th3;
            draw_both(o, first + 1, x1, y1);
            x2 = c->step_a[o2][0] * tw2 + c->extra_a[o2] + c->tiles_a[o2][0] * tw3 + x1;
            y2 = c->step_a[o2][1] * th2 + y1 + (c->tiles_a[o2][1] - 1) * th3;
            draw_both(o, *c->image_b + 1, x2, y2);
            x3 = c->step_b[o2][0] * tw2 + c->extra_b[o2] + c->tiles_b[o2][0] * tw3 + x2;
            y3 = c->step_b[o2][1] * th2 + y2 + (c->tiles_b[o2][1] - 1) * th3;
            o->draw_image(o->user_data, last, x3, y3);
        } else if (o2 == 3) {
            x1 = px;
            y1 = low - th3;
            draw_both(o, *c->image_a, x1, y1);
            x2 = c->step_a[3][0] * tw2 + c->extra_a[3] + c->tiles_a[3][0] * tw3 - 1 + x1;
            y2 = c->step_a[3][1] * th2 + y1 + (c->tiles_a[3][1] - 1) * th3;
            draw_both(o, *c->image_b, x2, y2);
            x3 = c->step_b[3][0] * tw2 + c->extra_b[3] + c->tiles_b[3][0] * tw3 - 2 + x2;
            y3 = c->step_b[3][1] * th2 + y2 + (c->tiles_b[3][1] - 1) * th3;
            last = *c->image_c;
            o->draw_image(o->user_data, last, x3, y3);
        } else {
            x1 = c->tiles_b[o2][0] * tw3 + c->step_b[o2][0] * tw2 + c->extra_b[o2] + px;
            y1 = c->step_b[o2][1] * th2 + low + (c->tiles_b[o2][1] - 1) * th3;
            draw_both(o, *c->image_a, x1, y1);
            x2 = c->tiles_a[o2][0] * tw3 + c->step_a[o2][0] * tw2 + c->extra_a[o2] + x1;
            y2 = c->step_a[o2][1] * th2 + y1 + (c->tiles_a[o2][1] - 1) * th3;
            draw_both(o, *c->image_b, x2, y2);
            x3 = x2;
            y3 = y2 - th3;
            last = *c->image_c;
            o->draw_image(o->user_data, last, x3, y3);
        }
        o->draw_top(o->user_data, last, x3, y3);
    }
    *c->draw_mask = 0;
}
