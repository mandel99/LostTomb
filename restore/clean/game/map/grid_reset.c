#include "pharaoh/map/grid_reset.h"
#include "pharaoh/core/memory_fill.h"
/* 0x0046FA40 */
void pharaoh_map_grids_clear_all(const PharaohMapGridResetContext *c)
{
    static const uint32_t sizes[PHARAOH_MAP_RESET_GRID_COUNT] = {
        0x32c40,0xcb10,0x19620,0x32c40,0xcb10,0xcb10,0x19620,0xcb10,0xcb10,
        0xcb10,0xcb10,0xcb10,0x19620,0xcb10,0xcb10,0xcb10,0xcb10,0xcb10
    };
    static const int32_t counts[PHARAOH_MAP_RESET_IMAGE_TABLE_COUNT] = {
        48,48,24,48,15,14,17,17,17,48,16
    };
    int32_t i;
    for (i = 0; i < PHARAOH_MAP_RESET_GRID_COUNT; ++i)
        pharaoh_memory_fill_bytes((uint32_t *)c->grids[i], sizes[i], 0);
    for (i = 0; i < 0x32c4; ++i) c->distance_grid[i] = UINT32_MAX;
    c->floods_reset(c->user);
    for (i = 0; i < PHARAOH_MAP_RESET_IMAGE_TABLE_COUNT; ++i)
        c->image_context_reset(c->user, c->image_tables[i], counts[i]);
    c->terrain_initialize_outside(c->user);
    c->random_init(c->user);
    c->alternate_terrain_init(c->user);
}
