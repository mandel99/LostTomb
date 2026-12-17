#include "map/RoutingSearch.h"
#include "map/TerrainFlags.h"
#include "core/MemoryFill.h"
#include "walker/WalkerMotionIds.h"

static int32_t RoutingTileIsEnterable(
    RoutingSearchState *state, int32_t offset)
{
    if (state->noFightingFriendly(state->userData, offset) == 0) return 0;
    const int8_t value = state->landCitizen[offset];
    return (value >= 0 || value == -3 ||
            (value == -1 && (state->terrain[offset] & TerrainFlagRubble) != 0u)) &&
        value < 5;
}

static void RoutingEnqueue(RoutingSearchState *state,
    int32_t offset, int32_t distance)
{
    state->distance[offset] = distance;
    state->queueItems[state->queueTail] = offset;
    if (++state->queueTail >= RoutingGridCells)
        state->queueTail = 0;
}

/* Complete two-callee C translation of Pharaoh.exe 0x00518B30. */
int32_t MapRoutingCitizenFindFirstOfAny(
    RoutingSearchState *state, int32_t sourceX, int32_t sourceY,
    const int32_t *targetOffsets, int32_t targetCount)
{
    static const int32_t neighborDelta[4] = {
        -RoutingGridWidth, 1, RoutingGridWidth, -1
    };

    MemoryFillBytes((uint32_t *)(void *)state->distance,
        RoutingGridCells * sizeof(*state->distance), 0);
    state->sourceOffset = state->gridStart +
        sourceY * RoutingGridWidth + sourceX;
    ++*state->totalRoutesCalculated;
    state->distance[state->sourceOffset] = 1;
    state->queueItems[0] = state->sourceOffset;
    state->queueHead = 0;
    state->queueTail = 1;

    do {
        const int32_t current = state->queueItems[state->queueHead];

        for (int32_t targetIndex = targetCount - 1;
             targetIndex >= 0; --targetIndex) {
            if (targetOffsets[targetIndex] == current)
                return targetIndex + 1;
        }

        const int32_t distance = state->distance[current] + 1;
        for (int32_t direction = WalkerDirectionTop; direction < 4; ++direction) {
            const int32_t next = current + neighborDelta[direction];
            if (state->distance[next] == 0 &&
                RoutingTileIsEnterable(state, next)) {
                RoutingEnqueue(state, next, distance);
            }
        }

        if (++state->queueHead >= RoutingGridCells)
            state->queueHead = 0;
    } while (state->queueHead != state->queueTail);

    return 0;
}
