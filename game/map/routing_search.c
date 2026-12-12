#include "pharaoh/map/routing_search.h"
#include "pharaoh/map/terrain_flags.h"
#include "pharaoh/core/memory_fill.h"

static int32_t routing_tile_is_enterable(
    PharaohRoutingSearchState *state, int32_t offset)
{
    if (state->no_fighting_friendly(state->user_data, offset) == 0) return 0;
    const int8_t value = state->land_citizen[offset];
    return (value >= 0 || value == -3 ||
            (value == -1 && (state->terrain[offset] & TerrainFlagRubble) != 0u)) &&
        value < 5;
}

static void routing_enqueue(PharaohRoutingSearchState *state,
    int32_t offset, int32_t distance)
{
    state->distance[offset] = distance;
    state->queue_items[state->queue_tail] = offset;
    if (++state->queue_tail >= PHARAOH_ROUTING_GRID_CELLS)
        state->queue_tail = 0;
}

/* Complete two-callee C translation of Pharaoh.exe 0x00518B30. */
int32_t pharaoh_map_routing_citizen_find_first_of_any(
    PharaohRoutingSearchState *state, int32_t source_x, int32_t source_y,
    const int32_t *target_offsets, int32_t target_count)
{
    static const int32_t neighbor_delta[4] = {
        -PHARAOH_ROUTING_GRID_WIDTH, 1, PHARAOH_ROUTING_GRID_WIDTH, -1
    };

    pharaoh_memory_fill_bytes((uint32_t *)(void *)state->distance,
        PHARAOH_ROUTING_GRID_CELLS * sizeof(*state->distance), 0);
    state->source_offset = state->grid_start +
        source_y * PHARAOH_ROUTING_GRID_WIDTH + source_x;
    ++state->total_routes_calculated;
    state->distance[state->source_offset] = 1;
    state->queue_items[0] = state->source_offset;
    state->queue_head = 0;
    state->queue_tail = 1;

    do {
        const int32_t current = state->queue_items[state->queue_head];

        for (int32_t target_index = target_count - 1;
             target_index >= 0; --target_index) {
            if (target_offsets[target_index] == current)
                return target_index + 1;
        }

        const int32_t distance = state->distance[current] + 1;
        for (int32_t direction = 0; direction < 4; ++direction) {
            const int32_t next = current + neighbor_delta[direction];
            if (state->distance[next] == 0 &&
                routing_tile_is_enterable(state, next)) {
                routing_enqueue(state, next, distance);
            }
        }

        if (++state->queue_head >= PHARAOH_ROUTING_GRID_CELLS)
            state->queue_head = 0;
    } while (state->queue_head != state->queue_tail);

    return 0;
}
