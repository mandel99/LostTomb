#include "monuments/PyramidFrontierSort.h"
#include "monuments/Stages.h"

#include <stddef.h>
#include "building/BuildingRecord.h"

_Static_assert(sizeof(PyramidLayoutEntry) == 8,
               "native pyramid layout entry stride");

void PyramidSortWorkList(
    PyramidFrontierSortState *state)
{
    const PyramidLayoutEntry *layout;
    BuildingRecord *firstBuilding;
    int32_t first;
    int32_t root;
    int32_t position;
    int32_t anchor;
    int32_t limit;
    int32_t index;

    if (state->frontierCount < 2) return;

    first = state->frontierParts[0];
    firstBuilding = &state->buildings[first];
    root = (int32_t)((uint32_t)first -
                     (uint32_t)(int32_t)firstBuilding->subtype);
    position = (int32_t)firstBuilding->pyramidWorkColumn +
               (int32_t)firstBuilding->pyramidWorkRow * 6;

    if (state->pyramidStyle == 5) {
        limit = 16;
        layout = state->mastabaLayouts +
                 (uint32_t)firstBuilding->pyramidSizeVariant * 16u;
    } else {
        limit = 60;
        layout = state->regularLayouts +
                 (uint32_t)firstBuilding->pyramidSizeVariant * 60u;
    }

    anchor = first;
    for (index = 0; index < limit; ++index) {
        anchor = (int32_t)((uint32_t)root + layout[index].partOffset);
        if (layout[index].position >= position) break;
    }

    state->sortOriginX = state->buildings[anchor].x;
    state->sortOriginY = state->buildings[anchor].y;
    state->sort(state->sortUserData, state->frontierParts,
                (uint32_t)state->frontierCount);
}

static int32_t FrontierDistance(const PyramidFrontierSortState *state,
    const BuildingRecord *buildings, uint32_t pyramidStyle,
    const MonumentLayoutPair *regularPairs,
    const MonumentLayoutPair *styleFivePairs, int32_t part)
{
    const BuildingRecord *b = state->buildings;
    int32_t dx = state->sortOriginX - b[part].x;
    int32_t dy = state->sortOriginY - b[part].y;
    int32_t best = dy * dy + dx * dx;
    int32_t pair = MonumentFindLayoutPair(buildings, part, pyramidStyle,
        regularPairs, styleFivePairs);
    if (pair > 0) {
        int32_t pairDx = state->sortOriginX - b[pair].x;
        int32_t pairDy = state->sortOriginY - b[pair].y;
        int32_t distance = pairDy * pairDy + pairDx * pairDx;
        if (best <= distance) best = distance;
    }
    return best;
}

int32_t PyramidFrontierCompare(const PyramidFrontierSortState *state,
    const void *buildings, uint32_t pyramidStyle,
    const struct MonumentLayoutPair *regularPairs,
    const struct MonumentLayoutPair *styleFivePairs,
    const int32_t *left, const int32_t *right)
{
    int32_t a = FrontierDistance(state, buildings, pyramidStyle, regularPairs,
        styleFivePairs, *left);
    int32_t b = FrontierDistance(state, buildings, pyramidStyle, regularPairs,
        styleFivePairs, *right);
    return b - a;
}
