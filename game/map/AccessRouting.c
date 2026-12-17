#include "map/TerrainFlags.h"
#include "map/AccessRouting.h"
#include "core/MemoryFill.h"

static uint32_t Advance(int32_t *cursor)
{
    uint32_t next = (uint32_t)*cursor + 1u;
    *cursor = (int32_t)next;
    if ((int32_t)next >= RoutingGridCells) {
        *cursor = 0;
        next = 0;
    }
    return next;
}

static uint32_t Begin(RoutingSearchState *s, int32_t x, int32_t y,
    int32_t targetX, int32_t targetY)
{
    MemoryFillBytes((uint32_t *)(void *)s->distance, 0x32c40, 0);
    s->sourceOffset = (int32_t)((uint32_t)s->gridStart +
        (uint32_t)y * RoutingGridWidth + (uint32_t)x);
    *s->totalRoutesCalculated =
        (int32_t)((uint32_t)*s->totalRoutesCalculated + 1u);
    s->distance[s->sourceOffset] = 1;
    s->queueItems[0] = s->sourceOffset;
    s->queueHead = 0;
    s->queueTail = 1;
    return (uint32_t)s->gridStart +
        (uint32_t)targetY * RoutingGridWidth + (uint32_t)targetX;
}

static void Enqueue(RoutingSearchState *s, uint32_t tile,
    uint32_t distance)
{
    s->distance[tile] = (int32_t)distance;
    s->queueItems[s->queueTail] = (int32_t)tile;
}

/* Complete native00517A40. No road/terrain test accompanies landCitizen>=0. */
uint8_t MapRoutingCitizenAccess(RoutingSearchState *s,
    int32_t x, int32_t y, int32_t targetX, int32_t targetY)
{
    static const int32_t delta[4] = {-228, 1, 228, -1};
    const uint32_t target = Begin(s, x, y, targetX, targetY);
    uint32_t tail = 1;
    do {
        const uint32_t tile = (uint32_t)s->queueItems[s->queueHead];
        if (tile == target) break;
        const uint32_t distance = (uint32_t)s->distance[tile] + 1u;
        for (uint32_t i = 0; i < 4; ++i) {
            const uint32_t next = tile + (uint32_t)delta[i];
            if (s->distance[next] == 0 && s->landCitizen[next] >= 0) {
                Enqueue(s, next, distance);
                tail = Advance(&s->queueTail);
            }
        }
        (void)Advance(&s->queueHead);
    } while ((uint32_t)s->queueHead != tail);
    return (uint8_t)(s->distance[target] != 0);
}

/* Reused AccessRepairFlood C; complete native00517C20. The first blocked
 * wall/canal/garden is cleared and returns immediately, before head advance. */
uint32_t MapRoutingClearFirstBlocker(AccessRepairMap *m,
    int32_t x, int32_t y, int32_t targetX, int32_t targetY)
{
    static const int32_t delta[4] = {-228, 1, 228, -1};
    RoutingSearchState *const s = m->routing;
    const uint32_t target = Begin(s, x, y, targetX, targetY);
    uint32_t tail = 1;
    do {
        const uint32_t tile = (uint32_t)s->queueItems[s->queueHead];
        if (tile == target) break;
        const uint32_t distance = (uint32_t)s->distance[tile] + 1u;
        for (uint32_t i = 0; i < 4; ++i) {
            const uint32_t next = tile + (uint32_t)delta[i];
            if (s->distance[next] != 0) continue;
            if (s->landCitizen[next] >= 0) {
                Enqueue(s, next, distance);
                tail = Advance(&s->queueTail);
            } else if ((m->terrain[next] & (TerrainFlagGarden|TerrainFlagCanal|TerrainFlagWall)) != 0) {
                m->edges[next] |= 0x40;
                m->terrain[next] &= TerrainMaskKeptOnClear;
                m->footprints[next] &= 0xf0;
                return 0;
            }
        }
        (void)Advance(&s->queueHead);
    } while ((uint32_t)s->queueHead != tail);
    return (uint32_t)(s->distance[target] != 0);
}
