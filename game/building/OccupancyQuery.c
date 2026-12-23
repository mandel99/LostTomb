#include "simulation/FloodSimulation.h"
#include "map/TerrainFlags.h"
#include "building/OccupancyQuery.h"

uint32_t RegionHasBlockingTile(OccupancyState *state,
    int32_t x, int32_t y, int32_t width, int32_t height, uint32_t mask)
{
    const uint32_t origin = state->gridOrigin + (uint32_t)y * 228u +
        (uint32_t)x;
    uint32_t row;
    *state->lastOrigin = origin;
    if (height > 0 && width > 0) {
        for (row = 0; (int32_t)row < height; ++row) {
            uint32_t column;
            for (column = 0; (int32_t)column < width; ++column) {
                const uint32_t tile = origin +
                    state->offsets[row * 6u + column].offset;
                if ((mask & TerrainFlagFloodplain) != 0u && state->objects[tile] != 0 &&
                    state->objects[tile]->isFloodplain == 0u) {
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
uint32_t RegionHasActiveOccupant(OccupancyState *state,
    int32_t x, int32_t y, int32_t width, int32_t height)
{
    return RegionHasBlockingTile(state, x, y, width, height,
        TerrainFlagFloodplain);
}

/* Complete full-EAX translation of Pharaoh.exe 0x004894D0. */
uint32_t BuildingRegionHasWater(
    OccupancyState *state, int32_t building)
{
    const BuildingRecord *record = &state->buildings[building];
    return RegionHasBlockingTile(state,
        record->x, record->y, 3, 3, TerrainFlagWater);
}

/* Complete typed translation of Pharaoh.exe 0x004894A0. */
uint32_t BuildingHasActiveOccupant(OccupancyState *state,
    int32_t building)
{
    const BuildingRecord *record = &state->buildings[building];
    return RegionHasActiveOccupant(state,
        record->x, record->y, 3, 3);
}

/* Complete one-callee C translation of Pharaoh.exe 0x00489180. */
void FarmReduceFertility(OccupancyState *state,
    int32_t building, int32_t percent, uint8_t *soilFertility)
{
    const BuildingRecord *record;
    uint32_t base;
    int32_t row;
    if ((uint8_t)BuildingHasActiveOccupant(state, building) == 0u)
        return;
    record = &state->buildings[building];
    base = state->gridOrigin + (uint32_t)record->x +
        (uint32_t)((int32_t)record->y * 228);
    *state->lastOrigin = base;
    for (row = 0; row < 3; ++row) {
        int32_t column;
        for (column = 0; column < 3; ++column) {
            const uint32_t tile = base +
                state->offsets[row * 6 + column].offset;
            int32_t fertility = (int32_t)((uint32_t)soilFertility[tile] *
                ((uint32_t)100 - (uint32_t)percent));
            fertility /= 100;
            if (fertility < 1) fertility = 1;
            soilFertility[tile] = (uint8_t)fertility;
        }
    }
}
