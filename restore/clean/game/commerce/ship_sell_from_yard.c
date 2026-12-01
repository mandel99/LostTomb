/* Exports loaded by a trade ship from a storage yard. */
#include "pharaoh/commerce/ship_sell_from_yard.h"

#include <stddef.h>
#include <string.h>

#include "pharaoh/core/percentage_adjust.h"

static int32_t get32(const uint8_t *p, size_t o)
{
    int32_t v;
    memcpy(&v, p + o, sizeof v);
    return v;
}

static int16_t get16(const uint8_t *p, size_t o)
{
    int16_t v;
    memcpy(&v, p + o, sizeof v);
    return v;
}

static void add32(uint8_t *p, size_t o, int32_t d)
{
    const int32_t v = get32(p, o) + d;
    memcpy(p + o, &v, sizeof v);
}

int32_t pharaoh_ship_sell_from_yard(const PharaohShipSellContext *c,
    const PharaohShipSellOperations *o, int32_t yard, int32_t resource, int32_t city,
    int32_t walker)
{
    uint8_t *loads_held = (uint8_t *)&c->walkers[walker] + 0x6f;
    const uint8_t *p;
    int32_t stock, loads, traded;

    if (c->buildings[yard].building_type != 0x48) {
        return 0;
    }
    stock = o->stock(o->user_data, yard, resource);
    if (*loads_held >= 0x0c || stock <= 99) {
        return 0;
    }
    loads = stock < 400 ? stock / 100 : 4;
    p = c->players + (size_t)*c->current_player * 0x49d8u;
    traded = get32(p, 0x48f0 + (size_t)resource * 4u);
    if (get16(p, 0x2826 + (size_t)resource * 2u) == 2) {
        const int32_t quota = get16(p, 0x286e + (size_t)resource * 2u) * 100;
        if (traded - loads * 100 < quota) {
            loads = (traded - quota) / 100;
        }
    } else if (traded - loads * 100 < c->export_limits[resource]) {
        loads = (traded - c->export_limits[resource]) / 100;
    }
    if (loads == 0) {
        return 0;
    }
    for (int32_t i = 0; i < loads; ++i) {
        uint8_t *q;
        const int32_t price = c->trade_prices[resource * 2 + 1];
        ++*loads_held;
        o->withdraw(o->user_data, *c->current_player, yard, resource, 100);
        q = c->players + (size_t)*c->current_player * 0x49d8u;
        if (get32(q, 0x45cc) < 1) {
            add32(q, 0x0c, price);
            add32(q, 0x2c64, price);
        } else {
            add32(q, 0x0c, pharaoh_adjust_by_percentage(price, 0x96));
            add32(q, 0x2c64, pharaoh_adjust_by_percentage(price, 0x96));
        }
        if (*loads_held > 0x0b) {
            return 1;
        }
        ++c->route_traded[c->cities[city].route_id * 36 + resource];
        o->record_bought(o->user_data, walker, resource);
    }
    return 1;
}
