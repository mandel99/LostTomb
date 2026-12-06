/* Trade ships and caravans leaving empire cities. */
#include "pharaoh/commerce/trader_spawn.h"

#include <stddef.h>
#include <string.h>

static uint8_t *player(const PharaohTraderSpawnContext *c)
{
    return c->players + (size_t)*c->current_player * 0x49d8u;
}

static int16_t get16(const uint8_t *p, size_t o) { int16_t v; memcpy(&v, p + o, 2); return v; }
static void put16(uint8_t *p, size_t o, int32_t v) { const int16_t w = (int16_t)v; memcpy(p + o, &w, 2); }
static int32_t get32(const uint8_t *p, size_t o) { int32_t v; memcpy(&v, p + o, 4); return v; }
static void put32(uint8_t *p, size_t o, int32_t v) { memcpy(p + o, &v, 4); }

static void cooldown(uint8_t *p, size_t o)
{
    put16(p, o, get16(p, o) < 1 ? 0 : get16(p, o) - 1);
}

static uint8_t *walker(const PharaohTraderSpawnContext *c, int32_t id)
{
    return c->walkers + (size_t)id * 0x184u;
}

void pharaoh_trader_spawn_update(const PharaohTraderSpawnContext *c,
    const PharaohTraderSpawnOperations *o)
{
    uint8_t *p = player(c);
    uint32_t counts[16] = {0};

    put16(p, 0x447c, 0);
    put16(p, 0x447e, 0);
    put32(p, 0x46a4, 0);
    counts[0] = *c->population_marker > 0;
    put32(p, 0x46a4, get32(p, 0x46a4) + o->count_luxury_kinds(o->user_data, counts));
    cooldown(p, 0x4480);
    cooldown(p, 0x4482);
    for (int32_t city = 1; city <= 60; ++city) {
        uint8_t *e = c->cities + (size_t)city * 0x6au;
        const int ship = e[0x58] == 1;
        int32_t candidates = 0, weight = 0, slot, actor;

        if (e[0] == 0 || e[5] == 0) {
            continue;
        }
        if (ship) {
            if (*c->dock_count < 1) {
                if (*c->dock_warning_timer < 1) {
                    *c->event_popup = 1;
                    o->post(o->user_data, 0x13c);
                    *c->dock_warning_timer = 0x180;
                } else {
                    --*c->dock_warning_timer;
                }
                continue;
            }
            if (*c->river_entry_x == -1 && *c->river_entry_y == -1) {
                continue;
            }
            put16(player(c), 0x447c, get16(player(c), 0x447c) + 1);
        } else {
            put16(player(c), 0x447e, get16(player(c), 0x447e) + 1);
        }
        for (int32_t r = 1; r < 0x24; ++r) {
            if ((e[6 + r] != 0 && o->has_trade_limit(o->user_data, city, r) != 0)
                    || (e[0x2a + r] != 0 && o->has_trade_limit(o->user_data, city, r) != 0)) {
                const int32_t fee = c->trade_fees[(size_t)e[4] * 36u + (size_t)r];
                ++candidates;
                weight += fee >= 0x1a ? 3 : fee >= 0x10 ? 2 : fee > 0 ? 1 : 0;
            }
        }
        if (candidates > 1) {
            weight = weight % candidates == 0 ? weight / candidates : weight / candidates + 1;
        }
        if (weight <= 0 || get16(e, 0x54) != 0) {
            continue;
        }
        for (slot = 0; slot < weight && slot < 3; ++slot) {
            if (get16(e, 0x5a + (size_t)slot * 2u) == 0) {
                break;
            }
        }
        if (slot >= weight || slot >= 3) {
            continue;
        }
        if (get16(e, 0x52) >= 1) {
            put16(e, 0x52, get16(e, 0x52) - 1);
            continue;
        }
        put16(e, 0x52, ship ? 30 : 4);
        p = player(c);
        if (ship) {
            uint8_t *w;
            if (*c->dock_count < 1 || (*c->river_entry_x == -1 && *c->river_entry_y == -1)
                    || get16(p, 0x4480) != 0 || get32(p, 0x47b4) >= 1) {
                continue;
            }
            actor = o->create_walker(o->user_data, (uint8_t)*c->current_player, 0x14,
                *c->river_entry_x, *c->river_entry_y, 0);
            w = walker(c, actor);
            put16(w, 0x74, 0x0c);
            w[0x6f] = 0;
            w[0x6e] = (uint8_t)city;
            w[0x38] = 8;
            put16(w, 0x36, 10);
            put16(e, 0x5a + (size_t)slot * 2u, actor);
            w[0x7a] = 0;
            return;
        }
        if (get16(p, 0x4482) != 0 || get32(p, 0x47b4) >= 1) {
            continue;
        }
        {
            const int32_t x = get16(p, 0x2778), y = get16(p, 0x277a);
            const int32_t first = o->create_walker(o->user_data, (uint8_t)*c->current_player, 0x13, x, y, 0);
            int32_t follower, last;
            put16(e, 0x5a + (size_t)slot * 2u, first);
            walker(c, first)[0x6e] = (uint8_t)city;
            walker(c, first)[0x38] = 8;
            put16(walker(c, first), 0x36, 10);
            follower = o->create_walker(o->user_data, (uint8_t)*c->current_player, 0x15,
                get16(player(c), 0x2778), get16(player(c), 0x277a), 0);
            walker(c, follower)[0x38] = 8;
            put16(walker(c, follower), 0x68, first);
            last = o->create_walker(o->user_data, (uint8_t)*c->current_player, 0x15,
                get16(player(c), 0x2778), get16(player(c), 0x277a), 0);
            walker(c, last)[0x38] = 8;
            put16(walker(c, last), 0x68, follower);
            return;
        }
    }
}
