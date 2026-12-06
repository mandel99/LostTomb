/* Animal/noncitizen reachability searches used by the herd and enemy army
 * updates (0x005181C0, 0x0051A420, 0x004EB4C0). */
#include "pharaoh/map/animal_routing.h"

#include "pharaoh/core/memory_fill.h"

enum {
    ROW = 0xe4,
    QUEUE_LAST = PHARAOH_ANIMAL_ROUTING_QUEUE_LENGTH - 1,
    TERRAIN_EXCLUDED = 0x80000
};

static int32_t start_search(const PharaohAnimalRoutingContext *c,
    int32_t x, int32_t y, int32_t dest_x, int32_t dest_y)
{
    pharaoh_memory_fill_bytes((uint32_t *)c->distance,
        PHARAOH_ANIMAL_ROUTING_QUEUE_LENGTH * 4u, 0);
    *c->source = *c->grid_origin + y * ROW + x;
    ++*c->search_count;
    c->distance[*c->source] = 1;
    c->queue[0] = *c->source;
    *c->queue_head = 0;
    *c->queue_tail = 1;
    return *c->grid_origin + dest_y * ROW + dest_x;
}

static void push(const PharaohAnimalRoutingContext *c, int32_t tile, int32_t value)
{
    c->distance[tile] = value;
    c->queue[*c->queue_tail] = tile;
    if (++*c->queue_tail > QUEUE_LAST) *c->queue_tail = 0;
}

static int advance_head(const PharaohAnimalRoutingContext *c)
{
    if (++*c->queue_head > QUEUE_LAST) *c->queue_head = 0;
    return *c->queue_head != *c->queue_tail;
}

static int land_passable(int8_t cost)
{
    return (cost >= 0 || cost == -3) && cost != 1 && cost != 3;
}

uint32_t pharaoh_map_routing_animal_can_travel(
    const PharaohAnimalRoutingContext *c, int32_t x, int32_t y,
    int32_t dest_x, int32_t dest_y)
{
    const int32_t dest = start_search(c, x, y, dest_x, dest_y);
    do {
        const int32_t tile = c->queue[*c->queue_head];
        int32_t next;
        if (tile == dest) break;
        next = c->distance[tile] + 1;
        if (c->distance[tile - ROW] == 0 && land_passable(c->land_routes[tile - ROW]))
            push(c, tile - ROW, next);
        if (c->distance[tile + 1] == 0 && land_passable(c->land_routes[tile + 1]))
            push(c, tile + 1, next);
        if (c->distance[tile + ROW] == 0 && land_passable(c->land_routes[tile + ROW]))
            push(c, tile + ROW, next);
        if (c->distance[tile - 1] == 0 &&
            pharaoh_map_no_fighting_friendly(c->fighting, tile - 1) != 0 &&
            land_passable(c->land_routes[tile - 1]))
            push(c, tile - 1, next);
    } while (advance_head(c));
    return c->distance[dest] != 0;
}

/* Weighted variant: route bytes 0..4 pass; 3 costs 40 extra, 1 costs 10. */
static void weighted_neighbor(const PharaohAnimalRoutingContext *c,
    int32_t tile, int32_t next)
{
    int8_t cost;
    if (c->distance[tile] != 0 ||
        pharaoh_map_no_fighting_enemy(c->fighting, tile) == 0) return;
    cost = c->citizen_routes[tile];
    if (cost < 0 || cost >= 5) return;
    push(c, tile, next + (cost == 3 ? 40 : cost == 1 ? 10 : 0));
}

static void building_neighbor(const PharaohAnimalRoutingContext *c,
    int32_t tile, int32_t next, int32_t building_id)
{
    int8_t cost;
    if (c->distance[tile] != 0 ||
        pharaoh_map_no_fighting_enemy(c->fighting, tile) == 0) return;
    cost = c->citizen_routes[tile];
    if (cost == 0 || cost == 2 ||
        (cost == 1 && c->building_grid[tile] == building_id))
        push(c, tile, next);
}

/* Cheapest queued entry from the head; stops early at best_cost. */
static int32_t pick_cheapest(const PharaohAnimalRoutingContext *c, int32_t *best_cost)
{
    const int32_t head = *c->queue_head, tail = *c->queue_tail;
    int32_t pick = head, cost = c->distance[c->queue[head]];
    int32_t i;

    if (*best_cost >= cost) return pick;
    if (head < tail) {
        for (i = head + 1; i < tail; ++i) {
            const int32_t value = c->distance[c->queue[i]];
            if (value < cost) {
                cost = value; pick = i;
                if (value <= *best_cost) break;
            }
        }
        *best_cost = cost;
        return pick;
    }
    for (i = head + 1; i < PHARAOH_ANIMAL_ROUTING_QUEUE_LENGTH; ++i) {
        const int32_t value = c->distance[c->queue[i]];
        if (value < cost) {
            cost = value; pick = i;
            if (value <= *best_cost) { *best_cost = cost; return pick; }
        }
    }
    if (*best_cost < cost) {
        for (i = 0; i < tail; ++i) {
            const int32_t value = c->distance[c->queue[i]];
            if (value < cost) { cost = value; pick = i; }
        }
    }
    *best_cost = cost;
    return pick;
}

uint32_t pharaoh_map_routing_weighted_distances(
    const PharaohAnimalRoutingContext *c, int32_t x, int32_t y,
    int32_t dest_x, int32_t dest_y, int32_t building_id, int32_t max_steps)
{
    const int32_t dest = start_search(c, x, y, dest_x, dest_y);
    ++*c->weighted_count;
    if (building_id == 0) {
        int32_t best_cost = 0, steps = 0;
        do {
            const int32_t pick = pick_cheapest(c, &best_cost);
            const int32_t tile = c->queue[pick];
            int32_t next;
            if (pick != *c->queue_head) c->queue[pick] = c->queue[*c->queue_head];
            if (tile == dest || ++steps > max_steps) break;
            next = c->distance[tile] + 1;
            weighted_neighbor(c, tile - ROW, next);
            weighted_neighbor(c, tile + 1, next);
            weighted_neighbor(c, tile + ROW, next);
            weighted_neighbor(c, tile - 1, next);
        } while (advance_head(c));
    } else {
        do {
            const int32_t tile = c->queue[*c->queue_head];
            int32_t next;
            if (tile == dest) break;
            next = c->distance[tile] + 1;
            building_neighbor(c, tile - ROW, next, building_id);
            building_neighbor(c, tile + 1, next, building_id);
            building_neighbor(c, tile + ROW, next, building_id);
            building_neighbor(c, tile - 1, next, building_id);
        } while (advance_head(c));
    }
    return c->distance[dest] != 0;
}

static int ring_candidate(const PharaohAnimalRoutingContext *c, int32_t x,
    int32_t y, const int32_t *tx, const int32_t *ty, int8_t mode)
{
    const int32_t tile = *c->cursor;
    return *tx >= 0 && *ty >= 0 && *tx < *c->map_width && *ty < *c->map_height &&
        c->blocked[tile] == 0 && (c->terrain[tile] & TERRAIN_EXCLUDED) == 0 &&
        (uint8_t)pharaoh_editor_terrain_kind_result(c->terrain_kind,
            c->terrain[tile], mode) != 0 &&
        pharaoh_map_routing_animal_can_travel(c, x, y, *tx, *ty) != 0;
}

uint32_t pharaoh_map_find_reachable_animal_tile(
    const PharaohAnimalRoutingContext *c, int32_t x, int32_t y,
    int32_t radius, int32_t *out_x, int32_t *out_y, int8_t terrain_mode)
{
    int32_t side = radius * 2 + 1, ring, i;
    int32_t corner;

    *out_x = x - radius;
    *out_y = y - radius;
    corner = *out_x + (y - radius) * ROW + *c->grid_origin;
    for (ring = 0; ring < ROW; ++ring) {
        *c->cursor = corner;
        for (i = 0; i < side; ++i) {
            if (ring_candidate(c, x, y, out_x, out_y, terrain_mode)) return 1;
            ++*c->cursor; ++*out_x;
        }
        --*c->cursor; --*out_x;
        for (i = 0; i < side; ++i) {
            if (ring_candidate(c, x, y, out_x, out_y, terrain_mode)) return 1;
            *c->cursor += ROW; ++*out_y;
        }
        *c->cursor -= ROW; --*out_y;
        for (i = 0; i < side; ++i) {
            if (ring_candidate(c, x, y, out_x, out_y, terrain_mode)) return 1;
            --*c->cursor; --*out_x;
        }
        ++*c->cursor; ++*out_x;
        for (i = 0; i < side; ++i) {
            if (ring_candidate(c, x, y, out_x, out_y, terrain_mode)) return 1;
            *c->cursor -= ROW; --*out_y;
        }
        *c->cursor += ROW; ++*out_y;
        if (radius == 0) return 0;
        side -= 2;
        corner += ROW + 1;
        ++*out_x; ++*out_y;
        --radius;
    }
    return 0;
}
