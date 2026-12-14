/* Animal/noncitizen reachability searches used by the herd and enemy army
 * updates (0x005181C0, 0x0051A420, 0x004EB4C0). */
#include "map/TerrainFlags.h"
#include "map/AnimalRouting.h"

#include "core/MemoryFill.h"

enum {
    ROW = 0xe4,
    QueueLast = AnimalRoutingQueueLength - 1
};

static int32_t StartSearch(const AnimalRoutingContext *c,
    int32_t x, int32_t y, int32_t destX, int32_t destY)
{
    MemoryFillBytes((uint32_t *)c->distance,
        AnimalRoutingQueueLength * 4u, 0);
    *c->source = *c->gridOrigin + y * ROW + x;
    ++*c->searchCount;
    c->distance[*c->source] = 1;
    c->queue[0] = *c->source;
    *c->queueHead = 0;
    *c->queueTail = 1;
    return *c->gridOrigin + destY * ROW + destX;
}

static void Push(const AnimalRoutingContext *c, int32_t tile, int32_t value)
{
    c->distance[tile] = value;
    c->queue[*c->queueTail] = tile;
    if (++*c->queueTail > QueueLast) *c->queueTail = 0;
}

static int AdvanceHead(const AnimalRoutingContext *c)
{
    if (++*c->queueHead > QueueLast) *c->queueHead = 0;
    return *c->queueHead != *c->queueTail;
}

static int LandPassable(int8_t cost)
{
    return (cost >= 0 || cost == -3) && cost != 1 && cost != 3;
}

uint32_t MapRoutingAnimalCanTravel(
    const AnimalRoutingContext *c, int32_t x, int32_t y,
    int32_t destX, int32_t destY)
{
    const int32_t dest = StartSearch(c, x, y, destX, destY);
    do {
        const int32_t tile = c->queue[*c->queueHead];
        int32_t next;
        if (tile == dest) break;
        next = c->distance[tile] + 1;
        if (c->distance[tile - ROW] == 0 && LandPassable(c->landRoutes[tile - ROW]))
            Push(c, tile - ROW, next);
        if (c->distance[tile + 1] == 0 && LandPassable(c->landRoutes[tile + 1]))
            Push(c, tile + 1, next);
        if (c->distance[tile + ROW] == 0 && LandPassable(c->landRoutes[tile + ROW]))
            Push(c, tile + ROW, next);
        if (c->distance[tile - 1] == 0 &&
            MapNoFightingFriendly(c->fighting, tile - 1) != 0 &&
            LandPassable(c->landRoutes[tile - 1]))
            Push(c, tile - 1, next);
    } while (AdvanceHead(c));
    return c->distance[dest] != 0;
}

/* Weighted variant: route bytes 0..4 pass; 3 costs 40 extra, 1 costs 10. */
static void WeightedNeighbor(const AnimalRoutingContext *c,
    int32_t tile, int32_t next)
{
    int8_t cost;
    if (c->distance[tile] != 0 ||
        MapNoFightingEnemy(c->fighting, tile) == 0) return;
    cost = c->citizenRoutes[tile];
    if (cost < 0 || cost >= 5) return;
    Push(c, tile, next + (cost == 3 ? 40 : cost == 1 ? 10 : 0));
}

static void BuildingNeighbor(const AnimalRoutingContext *c,
    int32_t tile, int32_t next, int32_t buildingId)
{
    int8_t cost;
    if (c->distance[tile] != 0 ||
        MapNoFightingEnemy(c->fighting, tile) == 0) return;
    cost = c->citizenRoutes[tile];
    if (cost == 0 || cost == 2 ||
        (cost == 1 && c->buildingGrid[tile] == buildingId))
        Push(c, tile, next);
}

/* Cheapest queued entry from the head; stops early at bestCost. */
static int32_t PickCheapest(const AnimalRoutingContext *c, int32_t *bestCost)
{
    const int32_t head = *c->queueHead, tail = *c->queueTail;
    int32_t pick = head, cost = c->distance[c->queue[head]];
    int32_t i;

    if (*bestCost >= cost) return pick;
    if (head < tail) {
        for (i = head + 1; i < tail; ++i) {
            const int32_t value = c->distance[c->queue[i]];
            if (value < cost) {
                cost = value; pick = i;
                if (value <= *bestCost) break;
            }
        }
        *bestCost = cost;
        return pick;
    }
    for (i = head + 1; i < AnimalRoutingQueueLength; ++i) {
        const int32_t value = c->distance[c->queue[i]];
        if (value < cost) {
            cost = value; pick = i;
            if (value <= *bestCost) { *bestCost = cost; return pick; }
        }
    }
    if (*bestCost < cost) {
        for (i = 0; i < tail; ++i) {
            const int32_t value = c->distance[c->queue[i]];
            if (value < cost) { cost = value; pick = i; }
        }
    }
    *bestCost = cost;
    return pick;
}

uint32_t MapRoutingWeightedDistances(
    const AnimalRoutingContext *c, int32_t x, int32_t y,
    int32_t destX, int32_t destY, int32_t buildingId, int32_t maxSteps)
{
    const int32_t dest = StartSearch(c, x, y, destX, destY);
    ++*c->weightedCount;
    if (buildingId == 0) {
        int32_t bestCost = 0, steps = 0;
        do {
            const int32_t pick = PickCheapest(c, &bestCost);
            const int32_t tile = c->queue[pick];
            int32_t next;
            if (pick != *c->queueHead) c->queue[pick] = c->queue[*c->queueHead];
            if (tile == dest || ++steps > maxSteps) break;
            next = c->distance[tile] + 1;
            WeightedNeighbor(c, tile - ROW, next);
            WeightedNeighbor(c, tile + 1, next);
            WeightedNeighbor(c, tile + ROW, next);
            WeightedNeighbor(c, tile - 1, next);
        } while (AdvanceHead(c));
    } else {
        do {
            const int32_t tile = c->queue[*c->queueHead];
            int32_t next;
            if (tile == dest) break;
            next = c->distance[tile] + 1;
            BuildingNeighbor(c, tile - ROW, next, buildingId);
            BuildingNeighbor(c, tile + 1, next, buildingId);
            BuildingNeighbor(c, tile + ROW, next, buildingId);
            BuildingNeighbor(c, tile - 1, next, buildingId);
        } while (AdvanceHead(c));
    }
    return c->distance[dest] != 0;
}

static int RingCandidate(const AnimalRoutingContext *c, int32_t x,
    int32_t y, const int32_t *tx, const int32_t *ty, int8_t mode)
{
    const int32_t tile = *c->cursor;
    return *tx >= 0 && *ty >= 0 && *tx < *c->mapWidth && *ty < *c->mapHeight &&
        c->blocked[tile] == 0 && (c->terrain[tile] & TerrainFlagOutsideMap) == 0 &&
        (uint8_t)EditorTerrainKindResult(c->terrainKind,
            c->terrain[tile], mode) != 0 &&
        MapRoutingAnimalCanTravel(c, x, y, *tx, *ty) != 0;
}

uint32_t MapFindReachableAnimalTile(
    const AnimalRoutingContext *c, int32_t x, int32_t y,
    int32_t radius, int32_t *outX, int32_t *outY, int8_t terrainMode)
{
    int32_t side = radius * 2 + 1, ring, i;
    int32_t corner;

    *outX = x - radius;
    *outY = y - radius;
    corner = *outX + (y - radius) * ROW + *c->gridOrigin;
    for (ring = 0; ring < ROW; ++ring) {
        *c->cursor = corner;
        for (i = 0; i < side; ++i) {
            if (RingCandidate(c, x, y, outX, outY, terrainMode)) return 1;
            ++*c->cursor; ++*outX;
        }
        --*c->cursor; --*outX;
        for (i = 0; i < side; ++i) {
            if (RingCandidate(c, x, y, outX, outY, terrainMode)) return 1;
            *c->cursor += ROW; ++*outY;
        }
        *c->cursor -= ROW; --*outY;
        for (i = 0; i < side; ++i) {
            if (RingCandidate(c, x, y, outX, outY, terrainMode)) return 1;
            --*c->cursor; --*outX;
        }
        ++*c->cursor; ++*outX;
        for (i = 0; i < side; ++i) {
            if (RingCandidate(c, x, y, outX, outY, terrainMode)) return 1;
            *c->cursor -= ROW; --*outY;
        }
        *c->cursor += ROW; ++*outY;
        if (radius == 0) return 0;
        side -= 2;
        corner += ROW + 1;
        ++*outX; ++*outY;
        --radius;
    }
    return 0;
}
