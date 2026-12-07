#include "pharaoh/map/scene_grid.h"

/* Complete C translation of Pharaoh.exe 0x0046F7B0. */
void pharaoh_map_grid_initialize(const PharaohMapGridInitializeContext *c)
{
    PharaohCityMapBounds *const b = c->bounds;
    int32_t y, top_half_left_x;

    b->minimum_x = (PHARAOH_MAP_GRID_WIDTH - *c->width) / 2;
    b->minimum_y = (PHARAOH_MAP_GRID_WIDTH - *c->height) / 2;
    b->maximum_x = b->minimum_x + *c->width - 1;
    b->maximum_y = b->minimum_y + *c->height - 1;
    b->center_x = (b->maximum_x + b->minimum_x) / 2;
    b->center_y = (b->maximum_y + b->minimum_y) / 2;
    top_half_left_x = b->center_y - b->minimum_y + b->minimum_x;
    for (y = b->minimum_y; y <= b->maximum_y; ++y, --top_half_left_x) {
        const int32_t row = y - b->minimum_y;
        int32_t left_x = top_half_left_x;
        if (y > b->center_y) left_x = b->minimum_x - b->center_y + y - 1;
        c->row_x_start[row] = left_x - b->minimum_x;
        c->row_x_end[row] = (b->center_x - left_x) * 2 + 2 - b->minimum_x +
            left_x;
        c->row_start_offset[row] = left_x + y * PHARAOH_MAP_GRID_WIDTH;
    }
}

/* Complete C translation of Pharaoh.exe 0x004771C0. */
void pharaoh_map_terrain_shrub_to_tree(const PharaohMapTerrainRowsContext *c)
{
    const int32_t rows = *c->row_count;
    int32_t row;
    for (row = 0; row < rows; ++row) {
        uint32_t remaining;
        uint32_t *tile;
        if (c->row_x_start[row] >= c->row_x_end[row]) continue;
        remaining = (uint32_t)c->row_x_end[row] - (uint32_t)c->row_x_start[row];
        tile = c->terrain + c->row_start_offset[row];
        do {
            if ((*tile & 0x10u) != 0) *tile = (*tile & ~0x10u) | 1u;
            ++tile;
        } while (--remaining != 0);
    }
}

/* Complete C translation of Pharaoh.exe 0x00476750. */
void pharaoh_map_terrain_mark_gardens(const PharaohMapGardenMarkContext *c)
{
    const int32_t first = *c->first_garden_image;
    int32_t row;
    for (row = 0; row < *c->row_count; ++row) {
        uint32_t remaining;
        int32_t tile;
        if (c->row_x_start[row] >= c->row_x_end[row]) continue;
        remaining = (uint32_t)c->row_x_end[row] - (uint32_t)c->row_x_start[row];
        tile = c->row_start_offset[row];
        do {
            const int32_t image = (int32_t)c->image_ids[tile];
            if (image >= first && image <= (int32_t)((uint32_t)first + 7u)) {
                c->terrain[tile] |= 0x20u;
                c->property_flags[tile] &= 0x7fu;
                c->overlay_values[tile] = 0;
            }
            ++tile;
        } while (--remaining != 0);
    }
}
