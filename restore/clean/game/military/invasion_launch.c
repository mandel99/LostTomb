/* Invasion troop and boat spawning. */
#include "pharaoh/military/invasion_launch.h"

#include <stddef.h>
#include <string.h>

#include "pharaoh/core/percentage_adjust.h"

static void put16(uint8_t *p, size_t o, int32_t v) { const int16_t w = (int16_t)v; memcpy(p + o, &w, 2); }
static void put32(uint8_t *p, size_t o, int32_t v) { memcpy(p + o, &v, 4); }

static uint8_t *walker(const PharaohInvasionLaunchContext *c, int32_t id)
{
    return c->walkers + (size_t)id * 0x184u;
}

static void next_counter(const PharaohInvasionLaunchContext *c)
{
    ++*c->invasion_counter;
    if (*c->invasion_counter > 32000) {
        *c->invasion_counter = 1;
    }
}

static int32_t entry_direction(const PharaohInvasionLaunchContext *c, int32_t x, int32_t y)
{
    if (y == 0) {
        return 4;
    }
    if (y >= *c->map_height - 1) {
        return 0;
    }
    if (x == 0) {
        return 2;
    }
    return x < *c->map_width - 1 ? 4 : 6;
}

static void resolve_point(const PharaohInvasionLaunchContext *c, int32_t index, int32_t *x, int32_t *y)
{
    *x = c->point_x[index];
    *y = c->point_y[index];
    if (*x == -1 || *y == -1) {
        *x = *c->entry_x;
        *y = *c->entry_y;
    }
}

/* Up to 16 per formation: one group, two halves, or thirds. */
static int32_t split(int32_t total, int32_t sizes[4])
{
    if (total <= 0) {
        return 0;
    }
    if (total <= 0x10) {
        sizes[0] = total;
        return 1;
    }
    if (total <= 0x20) {
        sizes[1] = total / 2;
        sizes[0] = total - total / 2;
        return 2;
    }
    sizes[1] = sizes[2] = total / 3;
    sizes[0] = total - 2 * (total / 3);
    return 3;
}

static int32_t launch_by_sea(const PharaohInvasionLaunchContext *c,
    const PharaohInvasionLaunchOperations *o, int32_t kind, int32_t size, int32_t point,
    int32_t target, int32_t event, const uint8_t *e)
{
    int32_t sea_x[3] = {0}, sea_y[3] = {0}, count = 0, index, x, y, direction, tile, boats;
    int32_t pick = 0, px, py;

    if (size >= 0x96) {
        size = 0x96;
    }
    next_counter(c);
    for (int32_t i = 0; i < 3; ++i) {
        if (c->sea_points[i] != -1) {
            sea_x[count] = c->sea_points[i];
            sea_y[count] = c->sea_points[i + 3];
            ++count;
        }
    }
    index = point - 1;
    for (int32_t tries = 8; tries < 0x10 && c->point_x[index] == -1; ++tries) {
        if (++index > 0x0f) {
            index = 8;
        }
    }
    resolve_point(c, index, &x, &y);
    direction = entry_direction(c, x, y);
    tile = *c->map_grid_start + y * 0xe4 + x;
    /* The native reads BYTE +0x36 through a null record for an invalid
       event index (an access fault); no boats are sent here instead. */
    boats = event == 0x8c ? size / 4 : e != NULL ? e[0x36] : 0;
    for (int32_t i = 0; i < boats; ++i) {
        int32_t id;
        uint8_t *w;
        if (kind == 0x0c) {
            id = o->create_walker(o->user_data, 0, 100, x, y, direction);
        } else {
            int32_t fx = x, fy = y;
            o->free_water_tile(o->user_data, &fx, &fy);
            id = o->create_walker(o->user_data, 0, 0x5d, fx, fy, direction);
        }
        w = walker(c, id);
        w[0x0d] = 0;
        w[0x38] = 8;
        put16(w, 0x36, i * 25 + 10);
        o->name_walker(o->user_data, id);
        w[0x65] = 1;
        w[0x76] = 1;
        put32(w, 0x180, 0);
        o->init_combat(o->user_data, id);
        w[0x80] = (uint8_t)*c->month;
    }
    if (count > 0) {
        pharaoh_random_generator_advance(&c->random);
        pick = (int32_t)(c->random.values->random_1_15_bit % (uint32_t)count);
    }
    if (size == 0) {
        return tile;
    }
    px = (int16_t)sea_x[pick];
    py = (int16_t)sea_y[pick];
    for (int32_t boat = 0; size != 0; ++boat) {
        int32_t load, id, fx = x, fy = y;
        uint8_t *w;
        if (size >= 0x10) {
            load = 0x10;
            size -= 0x10;
        } else {
            load = size;
            size = 0;
        }
        o->free_water_tile(o->user_data, &fx, &fy);
        id = o->create_walker(o->user_data, 0, kind == 0x0c ? 0x65 : 0x5c, fx, fy, direction);
        w = walker(c, id);
        put16(w, 0x30, px);
        put16(w, 0x32, py);
        w[0x0d] = 0;
        w[0x38] = 8;
        put16(w, 0x36, boat * 40 + 10);
        o->name_walker(o->user_data, id);
        w[0x65] = 1;
        w[0x76] = 1;
        put32(w, 0x180, 0);
        o->init_transport(o->user_data, id);
        w[0x130] = 1;
        put32(w, 0x16c, load);
        put32(w, 0x170, *c->invasion_counter);
        put32(w, 0x174, kind);
        put32(w, 0x178, target);
        put32(w, 0x17c, event);
    }
    return tile;
}

int32_t pharaoh_invasion_launch(const PharaohInvasionLaunchContext *c,
    const PharaohInvasionLaunchOperations *o, int32_t kind, int32_t size, int32_t point,
    int32_t target, int32_t event)
{
    uint8_t *e = NULL;
    int32_t groups[3], sizes[3][4], total, b, a, x, y, direction, tile, spawned = 0;
    uint32_t terrain;

    if (event >= 0 && event < *c->event_count) {
        e = c->events + (size_t)event * 0x7cu;
        e[0x32] = 1;
    }
    if (point >= 9 && point <= 0x10 && kind != 0x0d) {
        return launch_by_sea(c, o, kind, size, point, target, event, e);
    }
    total = pharaoh_adjust_by_percentage(size, c->difficulty_percent[*c->difficulty]);
    if (total >= 0x96) {
        total = 0x96;
    }
    next_counter(c);
    if (kind == 0x0c) {
        (void)pharaoh_adjust_by_percentage(total, *c->kingdom_percent_a);
        b = pharaoh_adjust_by_percentage(total, *c->kingdom_percent_b);
        a = pharaoh_adjust_by_percentage(total, *c->kingdom_percent_c);
    } else if (kind == 0x0d) {
        (void)pharaoh_adjust_by_percentage(total, *c->pharaoh_percent);
        b = pharaoh_adjust_by_percentage(total, 0);
        a = pharaoh_adjust_by_percentage(total, 0);
    } else {
        (void)pharaoh_adjust_by_percentage(total, *c->enemy_percent_a);
        b = pharaoh_adjust_by_percentage(total, *c->enemy_percent_b);
        a = pharaoh_adjust_by_percentage(total, *c->enemy_percent_c);
    }
    memset(sizes, 0, sizeof sizes);
    groups[0] = split(total - a - b, sizes[0]);
    groups[1] = split(b, sizes[1]);
    groups[2] = split(a, sizes[2]);
    if (kind == 0x0b) {
        x = *c->exit_x;
        y = *c->exit_y;
        if (x == -1 || y == -1) {
            x = *c->entry_x;
            y = *c->entry_y;
        }
    } else {
        int32_t valid = 0, index;
        for (int32_t i = 0; i < 8; ++i) {
            if (c->point_x[i] != -1) {
                ++valid;
            }
        }
        if (point == 8) {
            const uint32_t r = c->random.values->random_1_7_bit;
            index = (int32_t)(valid <= 2 ? r & 1u : valid <= 4 ? r & 3u : r & 7u);
        } else {
            index = point - 1;
        }
        for (int32_t tries = 0; tries < 8 && c->point_x[index] == -1; ++tries) {
            if (++index >= 8) {
                index = 0;
            }
        }
        resolve_point(c, index, &x, &y);
    }
    direction = entry_direction(c, x, y);
    tile = *c->map_grid_start + y * 0xe4 + x;
    terrain = c->terrain[tile];
    if ((terrain & 0x203u) != 0) {
        return -1;
    }
    if ((terrain & 4u) != 0) {
        if ((terrain & 0x40u) == 0) {
            return -1;
        }
    } else if ((terrain & 0xc108u) != 0) {
        o->collapse_cell(o->user_data, x, y, tile);
    }
    for (int32_t g = 0; g < 3; ++g) {
        int32_t type, rank = 10;
        if (groups[g] <= 0) {
            continue;
        }
        if (kind == 0x0c) {
            type = g == 1 ? 0x37 : g == 2 ? 0x38 : 0x36;
        } else if (kind == 0x0d) {
            type = 0x63;
            rank = 8;
        } else {
            type = g == 1 ? 0x2b : g == 2 ? 0x2d : 0x2c;
        }
        for (int32_t k = 0; k < groups[g]; ++k) {
            const int32_t formation = o->allocate_formation(o->user_data, type, rank, direction, x, y);
            uint8_t *f;
            if (formation <= 0) {
                continue;
            }
            f = c->formation_fields + (size_t)formation * 0x90u;
            put16(f, 0x0c, target);
            f[0x39] = (uint8_t)direction;
            f[0x32] = (uint8_t)kind;
            put16(f, 0x40, event);
            put16(f, 0x50, *c->invasion_counter);
            for (int32_t j = 0; j < sizes[g][k]; ++j) {
                const int32_t id = o->create_walker(o->user_data, 0, type, x, y, direction);
                uint8_t *w = walker(c, id);
                w[0x0d] = 0;
                w[0x38] = 9;
                put16(w, 0x36, (j + spawned * 20 + 1) * 10);
                put16(w, 0x60, formation);
                o->name_walker(o->user_data, id);
                w[0x65] = 1;
            }
            ++spawned;
        }
    }
    return tile;
}
