#include "pharaoh/building/occupancy_query.h"

uint32_t pharaoh_region_has_blocking_tile(PharaohOccupancyState *state,
    int32_t x, int32_t y, int32_t width, int32_t height, uint32_t mask)
{
    const uint32_t origin = state->grid_origin + (uint32_t)y * 228u +
        (uint32_t)x;
    uint32_t row;
    state->last_origin = origin;
    if (height > 0 && width > 0) {
        for (row = 0; (int32_t)row < height; ++row) {
            uint32_t column;
            for (column = 0; (int32_t)column < width; ++column) {
                const uint32_t tile = origin +
                    state->offsets[row * 6u + column].offset;
                if ((mask & 0x10000u) != 0u && state->objects[tile] != 0 &&
                    state->objects[tile][24] == 0u) {
                    return (tile & 0xffffff00u) | 1u;
                }
                if ((state->terrain[tile] & mask) != 0u)
                    return (tile & 0xffffff00u) | 1u;
            }
        }
    }
    return (uint32_t)height & 0xffffff00u;
}

/* Complete full-EAX translation of Pharaoh.exe 0x00489470. */
uint32_t pharaoh_region_has_active_occupant(PharaohOccupancyState *state,
    int32_t x, int32_t y, int32_t width, int32_t height)
{
    return pharaoh_region_has_blocking_tile(state, x, y, width, height,
        0x10000u);
}

/* Complete full-EAX translation of Pharaoh.exe 0x004894D0. */
uint32_t pharaoh_building_region_has_terrain_4(
    PharaohOccupancyState *state, int32_t building)
{
    const PharaohBuildingTypeRecord *record = &state->buildings[building];
    return pharaoh_region_has_blocking_tile(state,
        record->x, record->y, 3, 3, 4u);
}

/* Complete typed translation of Pharaoh.exe 0x004894A0. */
uint32_t pharaoh_building_has_active_occupant(PharaohOccupancyState *state,
    int32_t building)
{
    const PharaohBuildingTypeRecord *record = &state->buildings[building];
    return pharaoh_region_has_active_occupant(state,
        record->x, record->y, 3, 3);
}

/* Complete one-callee C translation of Pharaoh.exe 0x00489180. */
void pharaoh_farm_reduce_fertility(PharaohOccupancyState *state,
    int32_t building, int32_t percent, uint8_t *soil_fertility)
{
    const PharaohBuildingTypeRecord *record;
    uint32_t base;
    int32_t row;
    if ((uint8_t)pharaoh_building_has_active_occupant(state, building) == 0u)
        return;
    record = &state->buildings[building];
    base = state->grid_origin + (uint32_t)record->x +
        (uint32_t)((int32_t)record->y * 228);
    state->last_origin = base;
    for (row = 0; row < 3; ++row) {
        int32_t column;
        for (column = 0; column < 3; ++column) {
            const uint32_t tile = base +
                state->offsets[row * 6 + column].offset;
            int32_t fertility = (int32_t)((uint32_t)soil_fertility[tile] *
                ((uint32_t)100 - (uint32_t)percent));
            fertility /= 100;
            if (fertility < 1) fertility = 1;
            soil_fertility[tile] = (uint8_t)fertility;
        }
    }
}
