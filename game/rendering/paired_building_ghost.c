/* Two-part building construction ghost. */
#include "pharaoh/rendering/paired_building_ghost.h"
#include "pharaoh/map/terrain_flags.h"

#include <stddef.h>
#include <string.h>
#include "pharaoh/simulation/flood_simulation.h"
#include "pharaoh/scenario/player_record.h"

#define MASK_OK 0x1fe3u
#define MASK_RED 0xfffff863u

static int tile_occupied(const PharaohPairedGhostContext *c, int32_t tile)
{
    const PharaohFloodTile *flood = (const PharaohFloodTile *)(const void *)c->flood_tiles[tile];
    return (c->terrain[tile] & TerrainMaskNotClearOrFloodplain) != 0 || (flood != NULL && flood->is_floodplain == 0);
}

static void draw_variant(const PharaohPairedGhostContext *c, const PharaohPairedGhostOperations *o,
    int32_t px, int32_t py)
{
    int32_t variant;

    switch (*c->tool) {
    case 0x28: variant = 3; break;
    case 0x2d: variant = 4; break;
    case 0x2c: variant = 2; break;
    default: return;
    }
    o->draw_image(o->user_data, *c->base_image + variant, *c->tile_width3 + px + 4,
        *c->tile_height3 + py - 5);
}

void pharaoh_paired_building_ghost_draw(const PharaohPairedGhostContext *c,
    const PharaohPairedGhostOperations *o)
{
    const int32_t tile = *c->tile;
    int32_t px = 0, py = 0, red = 0, blocked = 0, treasury, o2, second, px2, py2;
    const int32_t first_count = c->part_sizes[*c->first_size];

    o->tile_to_pixel(o->user_data, *c->tile_x, *c->tile_y, &px, &py);
    if (*c->existing_count >= 6) {
        red = blocked = 1;
    }
    treasury = ((const PharaohScenarioPlayerRuntime *)(const void *)c->players + *c->current_player)->treasury;
    if (treasury <= -5000) {
        red = blocked = 1;
    }
    o2 = *c->orientation / 2;
    for (int32_t i = 0; i < first_count; ++i) {
        const int32_t t = tile + c->tile_offsets[o2][i];
        if (tile_occupied(c, t) || c->walker_ids[t] != 0) {
            blocked = 1;
        }
    }
    second = tile + c->second_tile_offset[o2];
    for (int32_t i = 0, n = c->part_sizes[*c->second_size]; i < n; ++i) {
        const int32_t t = second + c->tile_offsets[o2][i];
        if (tile_occupied(c, t) || c->walker_ids[t] != 0) {
            blocked = 1;
        }
    }
    px2 = c->second_step_a[o2][0] * *c->tile_width3 + c->second_step_b[o2][0] * *c->tile_width2
        + c->second_x_extra[o2] + px;
    if (blocked) {
        for (int32_t i = 0; i < first_count; ++i) {
            const int32_t t = tile + c->tile_offsets[o2][i];
            const uint32_t mask = tile_occupied(c, t) || red ? MASK_RED : MASK_OK;
            o->draw_masked(o->user_data, *c->arrow_image, c->pixel_offsets[i][0] + px,
                c->pixel_offsets[i][1] + py, mask);
        }
        py2 = c->second_step_a[o2][1] * *c->tile_height3 + c->second_step_b[o2][1] * *c->tile_height2
            + py + *c->tile_height3;
        for (int32_t i = 0, n = c->part_sizes[*c->second_size]; i < n; ++i) {
            const int32_t t = second + c->tile_offsets[o2][i];
            const uint32_t mask = tile_occupied(c, t) || c->walker_ids[t] != 0 || red
                ? MASK_RED : MASK_OK;
            o->draw_masked(o->user_data, *c->arrow_image, c->pixel_offsets[i][0] + px2,
                py2 - *c->tile_height3 + c->pixel_offsets[i][1], mask);
        }
        return;
    }
    py2 = c->second_step_b[o2][1] * *c->tile_height2
        + (c->second_step_a[o2][1] - 1) * *c->tile_height3 + py + *c->tile_height3;
    *c->draw_mask = (uint16_t)MASK_OK;
    if (*c->orientation != 0 && *c->orientation != 6) {
        o->draw_image(o->user_data, *c->base_image + 1, px2, py2);
        o->draw_top(o->user_data, *c->base_image + 1, px2, py2);
        o->draw_image(o->user_data, *c->base_image, px, py);
        o->draw_top(o->user_data, *c->base_image, px, py);
        draw_variant(c, o, px, py);
    } else {
        o->draw_image(o->user_data, *c->base_image, px, py);
        o->draw_top(o->user_data, *c->base_image, px, py);
        draw_variant(c, o, px, py);
        o->draw_image(o->user_data, *c->base_image + 1, px2, py2);
        o->draw_top(o->user_data, *c->base_image + 1, px2, py2);
    }
    *c->draw_mask = 0;
}
