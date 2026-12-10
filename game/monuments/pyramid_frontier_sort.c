#include "pharaoh/monuments/pyramid_frontier_sort.h"
#include "pharaoh/monuments/stages.h"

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

static int32_t frontier_distance(const PharaohPyramidFrontierSortState *state,
    const PharaohBuildingTypeRecord *buildings, uint32_t pyramid_style,
    const PharaohMonumentLayoutPair *regular_pairs,
    const PharaohMonumentLayoutPair *style_five_pairs, int32_t part)
{
    const PharaohPyramidBuildingRecord *b = state->buildings;
    int32_t dx = state->sort_origin_x - b[part].x;
    int32_t dy = state->sort_origin_y - b[part].y;
    int32_t best = dy * dy + dx * dx;
    int32_t pair = pharaoh_monument_find_layout_pair(buildings, part, pyramid_style,
        regular_pairs, style_five_pairs);
    if (pair > 0) {
        int32_t pair_dx = state->sort_origin_x - b[pair].x;
        int32_t pair_dy = state->sort_origin_y - b[pair].y;
        int32_t distance = pair_dy * pair_dy + pair_dx * pair_dx;
        if (best <= distance) best = distance;
    }
    return best;
}

int32_t pharaoh_pyramid_frontier_compare(const PharaohPyramidFrontierSortState *state,
    const void *buildings, uint32_t pyramid_style,
    const struct PharaohMonumentLayoutPair *regular_pairs,
    const struct PharaohMonumentLayoutPair *style_five_pairs,
    const int32_t *left, const int32_t *right)
{
    int32_t a = frontier_distance(state, buildings, pyramid_style, regular_pairs,
        style_five_pairs, *left);
    int32_t b = frontier_distance(state, buildings, pyramid_style, regular_pairs,
        style_five_pairs, *right);
    return b - a;
}
