#include "pharaoh/map/entertainer_distances.h"
#include "pharaoh/core/memory_fill.h"

static void enqueue_if_open(const PharaohAnimalRoutingContext *c,
    int32_t tile, int32_t distance, int32_t *tail)
{
    int32_t cost;
    if (c->distance[tile] != 0) return;
    cost = c->land_routes[tile];
    if (cost < 0 || cost > 2) return;
    c->distance[tile] = distance;
    *tail = *c->queue_tail;
    c->queue[*tail] = tile;
    ++*tail;
    *c->queue_tail = *tail;
    if (*tail > 0xcb0f) {
        *tail = 0;
        *c->queue_tail = 0;
    }
}

/* 0x00519A30 */
void pharaoh_map_routing_entertainer_distances(const PharaohAnimalRoutingContext *c,
    int32_t x, int32_t y)
{
    int32_t origin, tile, next_distance, head = 0, tail = 1;
    pharaoh_memory_fill_bytes((uint32_t *)c->distance, 0x32c40u, 0);
    origin = (int32_t)((uint32_t)*c->grid_origin + (uint32_t)y * 228u + (uint32_t)x);
    *c->source = origin;
    *c->search_count = (int32_t)((uint32_t)*c->search_count + 1u);
    c->distance[origin] = 1;
    c->queue[0] = origin;
    *c->queue_head = 0;
    *c->queue_tail = 1;
    do {
        tile = c->queue[head];
        next_distance = (int32_t)((uint32_t)c->distance[tile] + 1u);
        enqueue_if_open(c, tile - 228, next_distance, &tail);
        enqueue_if_open(c, tile + 1, next_distance, &tail);
        enqueue_if_open(c, tile + 228, next_distance, &tail);
        enqueue_if_open(c, tile - 1, next_distance, &tail);
        head = *c->queue_head + 1;
        *c->queue_head = head;
        if (head > 0xcb0f) {
            head = 0;
            *c->queue_head = 0;
        }
    } while (head != tail);
}
