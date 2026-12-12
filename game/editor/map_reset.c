#include "pharaoh/editor/map_reset.h"

#include <string.h>

enum {
    EDITOR_RECORD_BYTES = 0x2260,
    EDITOR_REGION_SOURCE_STRIDE = 1000,
    DEFAULT_MAP_IMAGE = 6,
    DEFAULT_CAMERA_X = 109,
    DEFAULT_CAMERA_Y = 218
};

/* Complete C translation of Pharaoh.exe 0x004DE200. */
void pharaoh_editor_apply_region_mask(
    PharaohEditorRegionMaskState *state, int32_t mask_index)
{
    const int32_t height = *state->grid_height;
    int32_t tile = *state->grid_start;
    const PharaohEditorRegionMaskPosition position =
        state->positions[mask_index];
    int32_t row;
    const uint8_t *source;

    if (height <= 0) return;
    /* Pixel data start, then the 1000-byte rows of the region atlas. */
    source = (const uint8_t *)((uintptr_t)*state->bitmap_buffer +
        *state->bitmap_header_tail +
        (uint32_t)position.y * EDITOR_REGION_SOURCE_STRIDE +
        (uint32_t)position.x);
    for (row = height; row != 0; --row) {
        const int32_t width = *state->grid_width;
        int32_t column;
        for (column = 0; column < width; ++column, ++tile) {
            switch (source[column]) {
            case 16: state->terrain[tile] = 2u; break;
            case 11: state->terrain[tile] = 1u; break;
            case 4: state->terrain[tile] = 4u; break;
            case 8: state->terrain[tile] = 0x40u; break;
            case 3: state->building_footprints[tile] |= 0x20u; break;
            default: break;
            }
        }
        source += EDITOR_REGION_SOURCE_STRIDE;
        tile += *state->grid_border_size;
    }
}

/* Complete C translation of Pharaoh.exe 0x00444B10. */
void pharaoh_editor_record_pool_clear(void *records, int32_t *count)
{
    memset(records, 0, EDITOR_RECORD_BYTES);
    *count = 0;
}

/* Complete C translation of Pharaoh.exe 0x0046FDA0. */
void pharaoh_editor_map_fill_default(PharaohEditorMapGrid *grid)
{
    const int32_t height = *grid->height;

    if (height <= 0) return;
    for (int32_t row = 0; row < height; ++row) {
        const int32_t left = grid->row_left[row];
        const int32_t right = grid->row_right[row];
        if (left < right) {
            int32_t *image = grid->images + grid->row_offsets[row];
            uint32_t count = (uint32_t)right - (uint32_t)left;
            do {
                *image++ = DEFAULT_MAP_IMAGE;
            } while (--count != 0u);
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004DE430. */
void pharaoh_editor_map_reset(PharaohEditorMapResetState *state,
    int32_t size_index)
{
    const PharaohEditorMapSize size = state->sizes[(uint32_t)size_index];
    PharaohScenarioMetadata *const m = state->metadata;
    PharaohSavedGameGeometry *const geometry = state->geometry;
    int32_t i;

    m->map_width = size.width;
    m->map_height = size.height;
    m->map_grid_start = size.grid_width;
    m->map_grid_border = size.grid_height;
    m->land_entry_x = m->land_entry_y = -1;
    m->land_exit_x = m->land_exit_y = -1;
    m->quake_x = m->quake_y = -1;
    m->river_entry_x = m->river_entry_y = -1;
    m->river_exit_x = m->river_exit_y = -1;
    /* The native clears the invasion points as 16-bit words. */
    for (i = 0; i < 8; ++i) {
        m->invasion_point_x[i] = -1;
        m->invasion_point_y[i] = -1;
    }
    for (i = 0; i < 4; ++i) {
        m->short_entry_x[i] = m->short_entry_y[i] = -1;
        m->wide_entry_x[i] = m->wide_entry_y[i] = -1;
    }
    for (i = 0; i < 8; ++i)
        m->fishing_point_x[i] = m->fishing_point_y[i] = -1;
    for (i = 0; i < 3; ++i)
        m->sea_landing_x[i] = m->sea_landing_y[i] = -1;
    geometry->width = m->map_width;
    geometry->height = m->map_height;
    geometry->grid_start = m->map_grid_start;
    geometry->grid_border = m->map_grid_border;

    state->prepare_rows(state->user_data);
    state->prepare_offsets(state->user_data);
    pharaoh_editor_map_fill_default(&state->grid);
    state->setup_map(state->user_data, *state->orientation, 1);
    state->connect_map(state->user_data, 0, 0, geometry->width - 1,
        geometry->height - 1, 0, 0);
    state->refresh_terrain(state->user_data);
    state->refresh_regions(state->user_data);
    state->refresh_editor(state->user_data);
    state->refresh_images(state->user_data);
    state->refresh_edges(state->user_data);
    state->refresh_final(state->user_data);
    *state->camera_x = DEFAULT_CAMERA_X;
    *state->camera_y = DEFAULT_CAMERA_Y;
    *state->map_view_orientation = 0;
}
