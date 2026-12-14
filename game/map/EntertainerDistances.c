#include "map/EntertainerDistances.h"
#include "core/MemoryFill.h"

static void EnqueueIfOpen(const AnimalRoutingContext *c,
    int32_t tile, int32_t distance, int32_t *tail)
{
    int32_t cost;
    if (c->distance[tile] != 0) return;
    cost = c->landRoutes[tile];
    if (cost < 0 || cost > 2) return;
    c->distance[tile] = distance;
    *tail = *c->queueTail;
    c->queue[*tail] = tile;
    ++*tail;
    *c->queueTail = *tail;
    if (*tail > 0xcb0f) {
        *tail = 0;
        *c->queueTail = 0;
    }
}

/* 0x00519A30 */
void MapRoutingEntertainerDistances(const AnimalRoutingContext *c,
    int32_t x, int32_t y)
{
    int32_t origin, tile, nextDistance, head = 0, tail = 1;
    MemoryFillBytes((uint32_t *)c->distance, 0x32c40u, 0);
    origin = (int32_t)((uint32_t)*c->gridOrigin + (uint32_t)y * 228u + (uint32_t)x);
    *c->source = origin;
    *c->searchCount = (int32_t)((uint32_t)*c->searchCount + 1u);
    c->distance[origin] = 1;
    c->queue[0] = origin;
    *c->queueHead = 0;
    *c->queueTail = 1;
    do {
        tile = c->queue[head];
        nextDistance = (int32_t)((uint32_t)c->distance[tile] + 1u);
        EnqueueIfOpen(c, tile - 228, nextDistance, &tail);
        EnqueueIfOpen(c, tile + 1, nextDistance, &tail);
        EnqueueIfOpen(c, tile + 228, nextDistance, &tail);
        EnqueueIfOpen(c, tile - 1, nextDistance, &tail);
        head = *c->queueHead + 1;
        *c->queueHead = head;
        if (head > 0xcb0f) {
            head = 0;
            *c->queueHead = 0;
        }
    } while (head != tail);
}
