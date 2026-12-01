/* Bazaar buyer source lists. */
#include "pharaoh/commerce/bazaar_sources.h"

#include <stddef.h>
#include <string.h>

static const int32_t luxury_index[4] = {9, 11, 10, 8};
static const int32_t luxury_resource[4] = {13, 19, 17, 15};

static int16_t get16(const uint8_t *p, size_t o) { int16_t v; memcpy(&v, p + o, 2); return v; }

static uint8_t *bld(const PharaohBazaarSourceContext *c, int32_t id)
{
    return c->buildings + (size_t)id * 0x108u;
}

static int nearby(const PharaohBazaarSourceContext *c, const uint8_t *source, const uint8_t *target)
{
    int32_t dx = get16(source, 0x06) - get16(target, 0x06);
    int32_t dy = get16(source, 0x08) - get16(target, 0x08);
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    *c->distance_x = dx;
    *c->distance_y = dy;
    return (dx > dy ? dx : dy) < 40;
}

static void append(const PharaohBazaarSourceContext *c, int32_t index, int32_t id, const uint8_t *source)
{
    const int32_t n = c->counts[index];
    c->sources[index][n] = id;
    c->tiles[index][n] = *c->map_grid_start + get16(source, 0x26) + get16(source, 0x28) * 0xe4;
    c->counts[index] = n + 1;
}

static int32_t player32(const PharaohBazaarSourceContext *c, size_t o)
{
    int32_t v;
    memcpy(&v, c->players + (size_t)*c->current_player * 0x49d8u + o, sizeof v);
    return v;
}

void pharaoh_bazaar_find_sources(const PharaohBazaarSourceContext *c,
    const PharaohBazaarSourceOperations *o, int32_t walker, int32_t building)
{
    uint8_t *target = bld(c, building);
    const size_t profile = (size_t)target[0xc1] * 0xc4u;
    uint8_t *home;

    memset(c->counts, 0, 27u * sizeof *c->counts);
    memset(c->tiles, 0, 27u * sizeof *c->tiles);
    memset(c->sources, 0, 27u * sizeof *c->sources);
    memset(c->selected, 0, 27u * sizeof *c->selected);
    for (int32_t store = 1; store <= *c->storage_count; ++store) {
        const uint8_t *s = c->storages + (size_t)store * 0xc4u;
        const int32_t id = get16(s, 0);
        const uint8_t *source;
        int16_t kind;
        if (s[4] == 0 || id == 0) {
            continue;
        }
        source = bld(c, id);
        if (source[0] != 1) {
            continue;
        }
        kind = get16(source, 0x10);
        if (kind == 0x47 || kind == 0xbf) {
            if (*c->editor_active != 0 || source[0x44] == 0 || get16(source, 0x20) <= 0
                    || source[0x14] != target[0x14] || !nearby(c, source, target)) {
                continue;
            }
            for (int32_t r = 1; r <= 8; ++r) {
                if (get16(source, 0x56 + (size_t)r * 2u) != 0 && c->storages[profile + 6 + (size_t)r] != 1
                        && get16(target, 0x56 + (size_t)(r - 1) * 2u) < 20000) {
                    append(c, r - 1, id, source);
                }
            }
        } else if (kind == 0x48 || kind == 0xc1) {
            if (source[0x44] == 0 || get16(source, 0x20) <= 0 || !nearby(c, source, target)) {
                continue;
            }
            for (int32_t r = 1; r <= 8; ++r) {
                int16_t trade;
                if (player32(c, 0x2a88 + (size_t)r * 4u) != 0 || o->storage_amount(o->user_data, id, r) <= 0) {
                    continue;
                }
                if (c->storages[profile + 6 + (size_t)r] == 1 || get16(target, 0x56 + (size_t)(r - 1) * 2u) >= 20000) {
                    continue;
                }
                memcpy(&trade, c->players + (size_t)*c->current_player * 0x49d8u + 0x2826 + (size_t)r * 2u,
                    sizeof trade);
                if (trade == 1 || trade == 3) {
                    append(c, r - 1, id, source);
                }
            }
            for (int32_t i = 0; i < 4; ++i) {
                const int32_t index = luxury_index[i], r = luxury_resource[i];
                if (player32(c, 0x2a88 + (size_t)r * 4u) != 0 || o->storage_amount(o->user_data, id, r) <= 0) {
                    continue;
                }
                if (c->storages[profile + 6 + (size_t)r] != 1
                        && get16(target, 0x56 + (size_t)index * 2u) < 20000) {
                    append(c, index, id, source);
                }
            }
        }
    }
    for (int32_t index = 0; index < 27; ++index) {
        int32_t pick;
        if (c->counts[index] == 0) {
            continue;
        }
        pick = o->nearest_tile(o->user_data, get16(target, 0x26), get16(target, 0x28),
            c->tiles[index], c->counts[index]);
        if (pick != 0) {
            c->selected[index] = o->follow_link(o->user_data, c->sources[index][pick - 1]);
        }
    }
    home = bld(c, get16(c->walkers + (size_t)walker * 0x184u, 0x5a));
    for (int32_t i = 0; i < 4; ++i) {
        const int16_t left = get16(home, 0x9e + (size_t)i * 2u);
        if (left > 0) {
            const int16_t v = (int16_t)(left - 1);
            memcpy(home + 0x9e + (size_t)i * 2u, &v, sizeof v);
        } else {
            c->counts[luxury_index[i]] = 0;
            c->selected[luxury_index[i]] = 0;
        }
    }
}
