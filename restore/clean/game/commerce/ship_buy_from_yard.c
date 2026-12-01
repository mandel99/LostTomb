/* Imports unloaded by a trade ship into a storage yard. */
#include "pharaoh/commerce/ship_buy_from_yard.h"

#include <stddef.h>
#include <string.h>

static void add32(uint8_t *p, size_t offset, int32_t delta)
{
    int32_t v;
    memcpy(&v, p + offset, sizeof v);
    v += delta;
    memcpy(p + offset, &v, sizeof v);
}

int32_t pharaoh_ship_buy_into_yard(const PharaohShipBuyContext *c,
    const PharaohShipBuyOperations *o, int32_t yard, int32_t resource, int32_t city,
    int32_t walker)
{
    const int16_t type = c->import->buildings[yard].building_type;
    const int32_t slot = c->cities[city].route_id * 36 + resource;
    int32_t limit, loads;
    int16_t allowed;

    if (type != 0x48 && type != 0xc1) {
        return 0;
    }
    limit = (o->ra_adjust(o->user_data, c->route_limits[slot]) - c->route_traded[slot]) * 100;
    if (limit >= 400) {
        limit = 400;
    } else if (limit < 0) {
        limit = 0;
    }
    loads = pharaoh_yard_import_capacity(c->import, yard, resource, limit);
    memcpy(&allowed, (uint8_t *)&c->walkers[walker] + 0x74, sizeof allowed);
    if (allowed < 0) {
        loads = allowed + 4;
    }
    if (loads < 4) {
        allowed = (int16_t)(allowed - loads + 4);
        memcpy((uint8_t *)&c->walkers[walker] + 0x74, &allowed, sizeof allowed);
    }
    if (loads == 0) {
        return 0;
    }
    for (; loads > 0; --loads) {
        uint8_t *p;
        int32_t price;
        o->deliver(o->user_data, *c->current_player, yard, resource, 100);
        p = c->players + (size_t)*c->current_player * 0x49d8u;
        price = c->buy_prices[resource * 2];
        add32(p, 0x0c, -price);
        add32(p, 0x2c6c, price);
        ++c->route_traded[c->cities[city].route_id * 36 + resource];
        o->record_sold(o->user_data, walker, resource);
    }
    return 1;
}
