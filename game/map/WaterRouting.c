#include "map/WaterRouting.h"
#include "core/MemoryFill.h"

static void WaterEnqueue(const WaterRoutingContext *c, uint32_t cell)
{
    uint32_t tail = *c->queueTail;
    c->queue[tail] = cell;
    ++tail;
    *c->queueTail = tail;
    if ((int32_t)tail > 51983) *c->queueTail = 0;
}

static void WaterAdvance(const WaterRoutingContext *c)
{
    const uint32_t head = *c->queueHead + 1u;
    *c->queueHead = head;
    if ((int32_t)head > 51983) *c->queueHead = 0;
}

static void WaterNeighbor(const WaterRoutingContext *c,
    uint32_t next, uint32_t cost)
{
    if (c->distance[next] == 0 && c->routingTiles[next] != 0xff &&
        c->routingTiles[next] != 0xfd) {
        c->distance[next] = cost;
        if (c->routingTiles[next] == 0xfe) c->distance[next] = cost + 4u;
        WaterEnqueue(c, next);
    }
}

/* Complete C reuse of active src/Unit02335.c and inactive mixed counterpart.
 * The native four neighbor blocks retain their north/east/south/west order. */
uint32_t WaterRoutingBuildDistance(
    const WaterRoutingContext *c, int32_t x, int32_t y)
{
    uint32_t iterations = 0;
    MemoryFillBytes(c->distance, 0x32c40, 0);
    const uint32_t start = (uint32_t)*c->origin + (uint32_t)y * 228u + (uint32_t)x;
    *c->start = start;
    if (c->routingTiles[start] == 0xfc) return 0;
    MemoryFillBytes((uint32_t *)(void *)c->deferredVisits, 0xcb10, 0);
    c->distance[start] = 1;
    c->queue[0] = start;
    *c->queueHead = 0;
    *c->queueTail = 1;
    do {
        if (++iterations > 50000u) return 1;
        const uint32_t cell = c->queue[*c->queueHead];
        if (c->routingTiles[cell] == 0xfe) {
            const int8_t old = (int8_t)c->deferredVisits[cell];
            c->deferredVisits[cell] = (uint8_t)((uint8_t)old + 1u);
            if (old < 4) {
                WaterEnqueue(c, cell);
                WaterAdvance(c);
                continue;
            }
        }
        const uint32_t cost = c->distance[cell] + 1u;
        WaterNeighbor(c, cell - 228u, cost);
        WaterNeighbor(c, cell + 1u, cost);
        WaterNeighbor(c, cell + 228u, cost);
        WaterNeighbor(c, cell - 1u, cost);
        WaterAdvance(c);
    } while (*c->queueHead != *c->queueTail);
    return 1;
}
