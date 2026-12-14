#include "map/ServiceVisit.h"

static uint32_t ServiceShift(int32_t service)
{
    return ((uint32_t)service * ServiceVisitBits) & 31u;
}

/* Complete C translation of Pharaoh.exe 0x0047E230. */
int32_t MapServiceVisitGet(
    const uint32_t *grid, int32_t service, int32_t gridOffset)
{
    return (int32_t)((grid[gridOffset] >> ServiceShift(service)) &
        ServiceVisitMax);
}

/* Complete C translation of Pharaoh.exe 0x0047E250. */
void MapServiceVisitIncrement(
    uint32_t *grid, int32_t service, int32_t gridOffset)
{
    const uint32_t shift = ServiceShift(service);
    const uint32_t previous = grid[gridOffset];
    const uint32_t value =
        (previous >> shift) & ServiceVisitMax;
    if (value < ServiceVisitMax) {
        const uint32_t nativeClearMask =
            (UINT32_C(7) << shift) ^ UINT32_C(0x0000ffff);
        grid[gridOffset] = (previous & nativeClearMask) |
            ((value + 1u) << shift);
    }
}

/* Complete C translation of Pharaoh.exe 0x0047E290. */
void MapServiceVisitDecay(ServiceVisitDecayState *state)
{
    const uint32_t next = (uint32_t)*state->counter + 1u;
    *state->counter = (int32_t)next;
    if ((int32_t)next < ServiceVisitDecayDays) return;

    *state->counter = 0;
    for (int32_t row = 0; row < state->rowCount; ++row) {
        const int32_t count = state->rowEnd[row] - state->rowStart[row];
        if (count <= 0) continue;
        uint32_t *cell = state->grid + state->rowOffsets[row];
        for (int32_t x = 0; x < count; ++x, ++cell) {
            uint32_t packed = *cell;
            if (packed != 0u) {
                for (uint32_t channel = 0;
                     channel < ServiceVisitChannels; ++channel) {
                    const uint32_t shift = channel * ServiceVisitBits;
                    const uint32_t value =
                        (packed >> shift) & ServiceVisitMax;
                    if (value != 0u) {
                        const uint32_t nativeClearMask =
                            (UINT32_C(7) << shift) ^
                            UINT32_C(0x0000ffff);
                        packed = (packed & nativeClearMask) |
                            ((value - 1u) << shift);
                    }
                }
            }
            *cell = packed;
        }
    }
}
