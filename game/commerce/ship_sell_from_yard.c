/* Exports loaded by a trade ship from a storage yard. */
#include "pharaoh/commerce/ship_sell_from_yard.h"
#include "pharaoh/building/building_type_ids.h"

#include <stddef.h>
#include <string.h>

#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/scenario/player_record.h"

static PharaohScenarioPlayerRuntime *current_player(const PharaohShipSellContext *c)
{
    return (PharaohScenarioPlayerRuntime *)(void *)c->players + *c->current_player;
}

static int32_t add_wrapped(int32_t value, int32_t d)
{
    return (int32_t)((uint32_t)value + (uint32_t)d);
}

int32_t pharaoh_ship_sell_from_yard(const PharaohShipSellContext *c,
    const PharaohShipSellOperations *o, int32_t yard, int32_t resource, int32_t city,
    int32_t walker)
{
    uint8_t *loads_held = &c->walkers[walker].trade_loads_held;
    const PharaohScenarioPlayerRuntime *p;
    int32_t stock, loads, traded;

    if (c->buildings[yard].building_type != BuildingStorageYard) {
        return 0;
    }
    stock = o->stock(o->user_data, yard, resource);
    if (*loads_held >= 0x0c || stock <= 99) {
        return 0;
    }
    loads = stock < 400 ? stock / 100 : 4;
    p = current_player(c);
    traded = (int32_t)p->resources_stored[resource];
    if (p->trade_status[resource] == 2) {
        const int32_t quota = p->trade_amount_hundreds[resource] * 100;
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
        PharaohScenarioPlayerRuntime *q;
        const int32_t price = c->trade_prices[resource * 2 + 1];
        ++*loads_held;
        o->withdraw(o->user_data, *c->current_player, yard, resource, 100);
        q = current_player(c);
        if (q->effect_timer_45cc < 1) {
            q->treasury = add_wrapped(q->treasury, price);
            q->trade_income_current_year = (uint32_t)add_wrapped((int32_t)q->trade_income_current_year, price);
        } else {
            const int32_t bonus = pharaoh_adjust_by_percentage(price, 150);
            q->treasury = add_wrapped(q->treasury, bonus);
            q->trade_income_current_year = (uint32_t)add_wrapped((int32_t)q->trade_income_current_year, bonus);
        }
        if (*loads_held > 0x0b) {
            return 1;
        }
        ++c->route_traded[c->cities[city].route_id * 36 + resource];
        o->record_bought(o->user_data, walker, resource);
    }
    return 1;
}
