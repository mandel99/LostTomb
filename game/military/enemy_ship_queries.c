#include "pharaoh/military/enemy_ship_queries.h"

/* Grid step to the tile ahead of a ship facing each direction (0x004A5C10). */
static const int32_t ram_tile_ahead[8] = {
    -PharaohShipGridStride, -PharaohShipGridStride + 1, 1, PharaohShipGridStride + 1,
    PharaohShipGridStride, PharaohShipGridStride - 1, -1, -PharaohShipGridStride - 1
};

/* Complete C translation of Pharaoh.exe 0x004A4850. The out values start as
   the native's reused argument slots (walker id and first y step). */
void pharaoh_enemy_ship_pick_escape_point(const PharaohEnemyShipContext *c,
    int32_t *x, int32_t *y, int32_t dx0, int32_t dy0, int32_t dx1, int32_t dy1,
    int32_t dx2, int32_t dy2, int32_t walker_id)
{
    const PharaohNavalWalker *s = &c->walkers[walker_id];
    int32_t out_x = walker_id, out_y = dy0, best = 0, distance;
    distance = c->water_farthest_on_line(c->user_data, s->x, s->y, s->x + dx0, s->y + dy0, &out_x, &out_y);
    if (distance >= 0) { *x = out_x; *y = out_y; best = distance; }
    distance = c->water_farthest_on_line(c->user_data, s->x, s->y, s->x + dx1, s->y + dy1, &out_x, &out_y);
    if (distance >= best) { *x = out_x; *y = out_y; best = distance; }
    distance = c->water_farthest_on_line(c->user_data, s->x, s->y, s->x + dx2, s->y + dy2, &out_x, &out_y);
    if (distance >= best) { *x = out_x; *y = out_y; }
    c->water_find_free_tile(c->user_data, x, y);
}

/* Complete C translation of Pharaoh.exe 0x004A5880. */
void pharaoh_enemy_ship_play_ram_sound(const PharaohEnemyShipContext *c, int32_t divisor)
{
    if ((uint32_t)(divisor - 1) < PharaohRamDivisorMaximum)
        c->play_sound(c->user_data, PharaohRamSoundFirst - 1 + divisor);
}

/* Complete C translation of Pharaoh.exe 0x004A59C0. */
__declspec(noinline) int32_t pharaoh_enemy_ship_find_ship_at(const PharaohEnemyShipContext *c,
    int32_t grid_offset, int32_t excluded)
{
    int32_t id = c->walker_grid[grid_offset];
    while (id != 0) {
        if (id != excluded) {
            const uint8_t type = c->walkers[id].type;
            if (type == PharaohWalkerTypeTransportShip || type == PharaohWalkerTypeWarship ||
                type == PharaohWalkerTypeFishingBoat)
                return id;
        }
        id = c->walkers[id].next_walker_on_tile;
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004A5C10. */
int32_t pharaoh_enemy_ship_find_ram_target(const PharaohEnemyShipContext *c, int32_t walker_id)
{
    const PharaohNavalWalker *s = &c->walkers[walker_id];
    const int32_t grid = *c->grid_origin + s->x + s->y * PharaohShipGridStride;
    const int32_t direction = s->direction;
    int32_t id;
    if ((uint32_t)direction > 7)
        return 0;
    id = pharaoh_enemy_ship_find_ship_at(c, grid, walker_id);
    if (id != 0)
        return id;
    return pharaoh_enemy_ship_find_ship_at(c, grid + ram_tile_ahead[direction], walker_id);
}

/* Complete C translation of Pharaoh.exe 0x004A5560. */
int32_t pharaoh_ship_find_closest(const PharaohEnemyShipContext *c,
    int32_t walker_id, int32_t size, int32_t any)
{
    const PharaohNavalWalker *s = &c->walkers[walker_id];
    int32_t best_id = 0, best_distance = 500000;
    int32_t row = *c->grid_origin + s->x + s->y * PharaohShipGridStride -
        (size / 2) * (PharaohShipGridStride + 1);
    for (int32_t dy = size; dy > 0; --dy, row += PharaohShipGridStride) {
        int32_t grid_offset = row;
        for (int32_t dx = size; dx > 0; --dx, ++grid_offset) {
            const int32_t id = any != 0 ?
                pharaoh_enemy_ship_find_ship_at(c, grid_offset, walker_id) :
                c->warship_find_target_at(c->user_data, grid_offset, walker_id);
            if (id != 0) {
                const PharaohNavalWalker *other = &c->walkers[id];
                const uint32_t delta_x = (uint32_t)(other->x - s->x);
                const uint32_t delta_y = (uint32_t)(other->y - s->y);
                const int32_t distance = (int32_t)(delta_x * delta_x + delta_y * delta_y);
                if (distance < best_distance) {
                    best_distance = distance;
                    best_id = id;
                }
            }
        }
    }
    return best_id;
}

/* Complete C translation of Pharaoh.exe 0x004AECE0. */
void pharaoh_enemy_ship_reroute_tick(const PharaohEnemyShipContext *c)
{
    const int32_t id = *c->current_walker_id;
    PharaohNavalWalker *s = &c->walkers[id];
    if (++s->reroute_ticks >= PharaohShipRerouteTicks) {
        s->reroute_ticks = 0;
        c->remove_route(c->user_data, id);
    }
}

/* Complete C translation of Pharaoh.exe 0x004AEAB0. */
uint8_t pharaoh_enemy_ship_landing_water_tile(const PharaohEnemyShipContext *c,
    int32_t *x, int32_t *y)
{
    for (int32_t index = 0; index < 3; ++index) {
        if (c->landing_x[index] != -1 && c->landing_y[index] != -1) {
            *x = c->landing_x[index];
            *y = c->landing_y[index];
            c->water_find_free_tile(c->user_data, x, y);
            return 1;
        }
    }
    return 0;
}
