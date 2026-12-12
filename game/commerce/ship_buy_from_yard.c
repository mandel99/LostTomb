/* Imports unloaded by a trade ship into a storage yard. */
#include "pharaoh/commerce/ship_buy_from_yard.h"

#include <stddef.h>
#include <string.h>
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/building/building_type_ids.h"


int32_t pharaoh_ship_buy_into_yard(const PharaohShipBuyContext *c,
    const PharaohShipBuyOperations *o, int32_t yard, int32_t resource, int32_t city,
    int32_t walker)
{
    const int16_t type = c->import->buildings[yard].building_type;
    int32_t slot, limit, loads;
    int16_t allowed;

    if (type != BuildingStorageYard && type != BuildingStorageYardUp) {
        return 0;
    }
    slot = c->cities[city].route_id * 36 + resource;
    limit = (o->ra_adjust(o->user_data, c->route_limits[slot]) - c->route_traded[slot]) * 100;
    if (limit >= 400) {
        limit = 400;
    } else if (limit < 0) {
        limit = 0;
    }
    loads = pharaoh_yard_import_capacity(c->import, yard, resource, limit);
    allowed = c->walkers[walker].ship_import_balance;
    if (allowed < 0) {
        loads = allowed + 4;
    }
    if (loads < 4) {
        allowed = (int16_t)(allowed - loads + 4);
        c->walkers[walker].ship_import_balance = allowed;
    }
    if (loads == 0) {
        return 0;
    }
    for (; loads > 0; --loads) {
        PharaohScenarioPlayerRuntime *p;
        int32_t price;
        o->deliver(o->user_data, *c->current_player, yard, resource, 100);
        p = (PharaohScenarioPlayerRuntime *)(void *)c->players + *c->current_player;
        price = c->buy_prices[resource * 2];
        p->treasury = (int32_t)((uint32_t)p->treasury - (uint32_t)price);
        p->trade_expense_current_year += (uint32_t)price;
        ++c->route_traded[c->cities[city].route_id * 36 + resource];
        o->record_sold(o->user_data, walker, resource);
    }
    return 1;
}
