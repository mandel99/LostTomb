/* Rotatable building construction ghost. */
#include "pharaoh/rendering/rotating_building_ghost.h"
#include "pharaoh/map/terrain_flags.h"

#include <stddef.h>
#include <string.h>
#include "pharaoh/simulation/flood_simulation.h"
#include "pharaoh/scenario/player_record.h"

void pharaoh_rotating_building_ghost_draw(const PharaohRotatingGhostContext *c,
    const PharaohRotatingGhostOperations *o)
{
    const uint8_t *props = c->building_properties + (size_t)*c->tool * 0x14u;
    const int32_t o2 = *c->orientation / 2;
    const int32_t x = *c->tile_x, y = *c->tile_y, tile = *c->tile;
    int32_t px = 0, py = 0, size, group, variant, frame, image, count, treasury;
    int red = 0, blocked = 0;

    o->tile_to_pixel(o->user_data, x, y, &px, &py);
    memcpy(&size, props, 4);
    memcpy(&group, props + 8, 4);
    if (o->key_state(o->user_data, 0x52) == -0x7fff) {
        ++*c->rotation;
    }
    if (*c->rotation > 0x0f) {
        *c->rotation = 0;
    }
    variant = *c->rotation % 4;
    frame = (*c->rotation + 4) / 4;
    if (frame > 3) {
        frame = 0;
    }
    if (variant < 2) {
        image = c->image_groups[group][1] + variant * 4;
    } else {
        image = (size == 1 ? *c->rotated_size1 : size == 2 ? *c->rotated_size2 : *c->rotated_other)
            - 8 + variant * 4;
    }
    if (*c->editor_active == 0 && (x < 3 || *c->map_width - 3 <= x - 1 + size || y < 3
            || *c->map_height - 3 <= y - 1 + size)) {
        red = blocked = 1;
    }
    count = c->part_sizes[size];
    for (int32_t i = 0; i < count; ++i) {
        const int32_t t = c->tile_offsets[o2][i] + tile;
        const PharaohFloodTile *flood = (const PharaohFloodTile *)(const void *)c->flood_tiles[t];
        if ((c->terrain[t] & TerrainFlagFloodplain) != 0 || (flood != NULL && flood->is_floodplain == 0)) {
            red = blocked = 1;
        }
        if ((c->terrain[t] & TerrainMaskNotClear) != 0 || c->walker_ids[t] != 0) {
            blocked = 1;
        }
    }
    treasury = ((const PharaohScenarioPlayerRuntime *)(const void *)c->players + *c->current_player)->treasury;
    if (treasury < -4999) {
        red = 1;
    } else if (!blocked) {
        *c->draw_mask = 0x1fe3;
        o->draw_image(o->user_data, image + frame, px, py);
        o->draw_top(o->user_data, image + frame, px, py);
        *c->draw_mask = 0;
        return;
    }
    for (int32_t i = 0; i < count; ++i) {
        const int32_t t = c->tile_offsets[o2][i] + tile;
        const int occupied = (c->terrain[t] & TerrainMaskNotClear) != 0 || c->walker_ids[t] != 0;
        o->draw_masked(o->user_data, *c->arrow_image, c->pixel_offsets[i][0] + px,
            c->pixel_offsets[i][1] + py, red || occupied ? 0xfffff863u : 0x1fe3u);
    }
}
