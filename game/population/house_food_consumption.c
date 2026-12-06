/* Monthly house food consumption. */
#include "pharaoh/population/house_food_consumption.h"

#include <stddef.h>
#include <string.h>

#include "pharaoh/core/percentage_adjust.h"

static uint8_t *player(const PharaohHouseFoodContext *c)
{
    return c->players + (size_t)*c->current_player * 0x49d8u;
}

static int32_t get32(const uint8_t *p, size_t o) { int32_t v; memcpy(&v, p + o, 4); return v; }
static void put32(uint8_t *p, size_t o, int32_t v) { memcpy(p + o, &v, 4); }
static int16_t get16(const uint8_t *p, size_t o) { int16_t v; memcpy(&v, p + o, 2); return v; }
static void put16(uint8_t *p, size_t o, int32_t v) { const int16_t w = (int16_t)v; memcpy(p + o, &w, 2); }

static int32_t inventory_index(int32_t resource)
{
    if (resource >= 1 && resource <= 8) {
        return resource - 1;
    }
    switch (resource) {
    case 0x0d: return 9;
    case 0x0f: return 8;
    case 0x11: return 10;
    case 0x13: return 11;
    default: return -1;
    }
}

void pharaoh_house_food_consumption(const PharaohHouseFoodContext *c,
    const PharaohHouseFoodOperations *o)
{
    int32_t rate, total = 0;
    uint8_t *p;

    o->rebuild_food(o->user_data, *c->current_player);
    p = player(c);
    put32(p, 0x2974, 0);
    put32(p, 0x20, 0);
    rate = o->consumption_rate(o->user_data, *c->current_player);
    put32(player(c), 0x2974, 1);
    for (int32_t id = 1; id <= *c->highest_building; ++id) {
        uint8_t *b = c->buildings + (size_t)id * 0x108u;
        int32_t types, amount;
        if (b[0] != 1 || b[5] == 0) {
            continue;
        }
        types = get32(c->house_food_types + (size_t)get16(b, 0x12) * 0x58u, 0);
        amount = pharaoh_adjust_by_percentage(get16(b, 0x1c), rate);
        if (types > 1) {
            amount /= types;
        }
        b[0x7f] = 0;
        if (*c->editor_active != 0) {
            put16(b, 0x54, amount);
            b[0x7f] = 1;
            put32(player(c), 0x2970, 1);
            continue;
        }
        if (types <= 0) {
            continue;
        }
        for (int32_t i = 0; i < *c->food_count; ++i) {
            size_t slot;
            int16_t stock;
            if (c->food_resources[i] == 0) {
                continue;
            }
            /* index -1 addresses WORD +0x52, as the native table lookup does. */
            slot = (size_t)(0x54 + inventory_index(c->food_resources[i]) * 2);
            stock = get16(b, slot);
            if (stock >= amount) {
                put16(b, slot, stock - amount);
                total += amount;
                ++b[0x7f];
            } else if (stock != 0) {
                put16(b, slot, 0);
                total += amount;
                ++b[0x7f];
            }
            p = player(c);
            if (get32(p, 0x2974) < (int32_t)b[0x7f]) {
                put32(p, 0x2974, b[0x7f]);
            }
            if (types <= (int32_t)b[0x7f]) {
                break;
            }
        }
    }
    p = player(c);
    put32(p, 0x45dc, total);
    put32(p, 0x45e0, get32(p, 0x45e4));
    put32(p, 0x45e4, 0);
}
