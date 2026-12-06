#include "pharaoh/monuments/pyramid_frontier_sort.h"

#include <stddef.h>

_Static_assert(sizeof(PharaohPyramidBuildingRecord) == 0x108,
               "native building stride");
_Static_assert(offsetof(PharaohPyramidBuildingRecord, x) == 6,
               "native building x offset");
_Static_assert(offsetof(PharaohPyramidBuildingRecord, root_offset) == 0x12,
               "native building root offset");
_Static_assert(offsetof(PharaohPyramidBuildingRecord, size_variant) == 0x54,
               "native pyramid size offset");
_Static_assert(offsetof(PharaohPyramidBuildingRecord, frontier_column) == 0x56,
               "native pyramid frontier position offset");
_Static_assert(sizeof(PharaohPyramidLayoutEntry) == 8,
               "native pyramid layout entry stride");

void pharaoh_pyramid_sort_work_list(
    PharaohPyramidFrontierSortState *state)
{
    const PharaohPyramidLayoutEntry *layout;
    PharaohPyramidBuildingRecord *first_building;
    int32_t first;
    int32_t root;
    int32_t position;
    int32_t anchor;
    int32_t limit;
    int32_t index;

    if (state->frontier_count < 2) return;

    first = state->frontier_parts[0];
    first_building = &state->buildings[first];
    root = (int32_t)((uint32_t)first -
                     (uint32_t)(int32_t)first_building->root_offset);
    position = (int32_t)first_building->frontier_column +
               (int32_t)first_building->frontier_row * 6;

    if (state->pyramid_style == 5) {
        limit = 16;
        layout = state->mastaba_layouts +
                 (uint32_t)first_building->size_variant * 16u;
    } else {
        limit = 60;
        layout = state->regular_layouts +
                 (uint32_t)first_building->size_variant * 60u;
    }

    anchor = first;
    for (index = 0; index < limit; ++index) {
        anchor = (int32_t)((uint32_t)root + layout[index].part_offset);
        if (layout[index].position >= position) break;
    }

    state->sort_origin_x = state->buildings[anchor].x;
    state->sort_origin_y = state->buildings[anchor].y;
    state->sort(state->sort_user_data, state->frontier_parts,
                (uint32_t)state->frontier_count);
}
