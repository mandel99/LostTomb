/* Trade ships and caravans leaving empire cities. */
#include "pharaoh/commerce/trader_spawn.h"

#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/walker/record_queries.h"

#include <stddef.h>

static PharaohScenarioPlayerRuntime *player(const PharaohTraderSpawnContext *c)
{
    return (PharaohScenarioPlayerRuntime *)(void *)c->players + *c->current_player;
}

static void cooldown(int16_t *timer)
{
    *timer = (int16_t)(*timer < 1 ? 0 : *timer - 1);
}

static PharaohWalkerQueryRecord *walker(const PharaohTraderSpawnContext *c, int32_t id)
{
    return (PharaohWalkerQueryRecord *)(void *)c->walkers + id;
}

void pharaoh_trader_spawn_update(const PharaohTraderSpawnContext *c,
    const PharaohTraderSpawnOperations *o)
{
    PharaohScenarioPlayerRuntime *p = player(c);
    uint32_t counts[16] = {0};

    p->sea_trade_cities = 0;
    p->land_trade_cities = 0;
    p->luxury_kinds_available = 0;
    counts[0] = *c->population_marker > 0;
    p->luxury_kinds_available += o->count_luxury_kinds(o->user_data, counts);
    cooldown(&p->sea_trader_cooldown);
    cooldown(&p->land_trader_cooldown);
    for (int32_t city = 1; city <= 60; ++city) {
        PharaohEmpireCityRecord *e = (PharaohEmpireCityRecord *)(void *)c->cities + city;
        const int ship = e->is_sea_trade == 1;
        int32_t candidates = 0, weight = 0, slot, actor;

        if (e->in_use == 0 || e->is_open == 0) {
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
            ++player(c)->sea_trade_cities;
        } else {
            ++player(c)->land_trade_cities;
        }
        for (int32_t r = 1; r < 0x24; ++r) {
            if ((e->buys[r] != 0 && o->has_trade_limit(o->user_data, city, r) != 0)
                    || (e->sells[r] != 0 && o->has_trade_limit(o->user_data, city, r) != 0)) {
                const int32_t fee = c->trade_fees[(size_t)e->route_id * 36u + (size_t)r];
                ++candidates;
                weight += fee >= 0x1a ? 3 : fee >= 0x10 ? 2 : fee > 0 ? 1 : 0;
            }
        }
        if (candidates > 1) {
            weight = weight % candidates == 0 ? weight / candidates : weight / candidates + 1;
        }
        if (weight <= 0 || e->trader_blocked != 0) {
            continue;
        }
        for (slot = 0; slot < weight && slot < 3; ++slot) {
            if (e->trader_walkers[slot] == 0) {
                break;
            }
        }
        if (slot >= weight || slot >= 3) {
            continue;
        }
        if (e->trader_entry_delay >= 1) {
            --e->trader_entry_delay;
            continue;
        }
        e->trader_entry_delay = ship ? 30 : 4;
        p = player(c);
        if (ship) {
            PharaohWalkerQueryRecord *w;
            if (*c->dock_count < 1 || (*c->river_entry_x == -1 && *c->river_entry_y == -1)
                    || p->sea_trader_cooldown != 0 || p->effect_timer_47b4 >= 1) {
                continue;
            }
            actor = o->create_walker(o->user_data, (uint8_t)*c->current_player, 0x14,
                *c->river_entry_x, *c->river_entry_y, 0);
            w = walker(c, actor);
            w->ship_import_balance = 0x0c;
            w->trade_loads_held = 0;
            w->trade_city_id = (uint8_t)city;
            w->action_state = TradeShipActionWaiting;
            w->wait_ticks = 10;
            e->trader_walkers[slot] = (int16_t)actor;
            w->carrier_stock_index = 0;
            return;
        }
        if (p->land_trader_cooldown != 0 || p->effect_timer_47b4 >= 1) {
            continue;
        }
        {
            const int32_t x = p->kingdom_entry_x, y = p->kingdom_entry_y;
            const int32_t first = o->create_walker(o->user_data, (uint8_t)*c->current_player, 0x13, x, y, 0);
            int32_t follower, last;
            e->trader_walkers[slot] = (int16_t)first;
            walker(c, first)->trade_city_id = (uint8_t)city;
            walker(c, first)->action_state = TradeCaravanActionWaiting;
            walker(c, first)->wait_ticks = 10;
            follower = o->create_walker(o->user_data, (uint8_t)*c->current_player, 0x15,
                player(c)->kingdom_entry_x, player(c)->kingdom_entry_y, 0);
            walker(c, follower)->action_state = TradeCaravanActionWaiting; /* the donkeys do not switch on it */
            walker(c, follower)->leading_walker_id = (int16_t)first;
            last = o->create_walker(o->user_data, (uint8_t)*c->current_player, 0x15,
                player(c)->kingdom_entry_x, player(c)->kingdom_entry_y, 0);
            walker(c, last)->action_state = TradeCaravanActionWaiting;
            walker(c, last)->leading_walker_id = (int16_t)follower;
            return;
        }
    }
}
