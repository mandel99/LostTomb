/* Exports loaded by a trade ship from a storage yard. */
#include "commerce/ShipSellFromYard.h"
#include "building/BuildingTypeIds.h"

#include <stddef.h>
#include <string.h>

#include "core/PercentageAdjust.h"
#include "scenario/PlayerRecord.h"
#include "commerce/TradeIds.h"

static ScenarioPlayerRuntime *CurrentPlayer(const ShipSellContext *c)
{
    return (ScenarioPlayerRuntime *)(void *)c->players + *c->currentPlayer;
}

static int32_t AddWrapped(int32_t value, int32_t d)
{
    return (int32_t)((uint32_t)value + (uint32_t)d);
}

int32_t ShipSellFromYard(const ShipSellContext *c,
    const ShipSellOperations *o, int32_t yard, int32_t resource, int32_t city,
    int32_t walker)
{
    uint8_t *loadsHeld = &c->walkers[walker].tradeLoadsHeld;
    const ScenarioPlayerRuntime *p;
    int32_t stock, loads, traded;

    if (c->buildings[yard].buildingType != StorageYard) {
        return 0;
    }
    stock = o->stock(o->userData, yard, resource);
    if (*loadsHeld >= 0x0c || stock <= 99) {
        return 0;
    }
    loads = stock < 400 ? stock / 100 : 4;
    p = CurrentPlayer(c);
    traded = (int32_t)p->resourcesStored[resource];
    if (p->tradeStatus[resource] == TradeStatusExport) {
        const int32_t quota = p->tradeAmountHundreds[resource] * 100;
        if (traded - loads * 100 < quota) {
            loads = (traded - quota) / 100;
        }
    } else if (traded - loads * 100 < c->exportLimits[resource]) {
        loads = (traded - c->exportLimits[resource]) / 100;
    }
    if (loads == 0) {
        return 0;
    }
    for (int32_t i = 0; i < loads; ++i) {
        ScenarioPlayerRuntime *q;
        const int32_t price = c->tradePrices[resource * 2 + 1];
        ++*loadsHeld;
        o->withdraw(o->userData, *c->currentPlayer, yard, resource, 100);
        q = CurrentPlayer(c);
        if (q->effectTimer45cc < 1) {
            q->treasury = AddWrapped(q->treasury, price);
            q->tradeIncomeCurrentYear = (uint32_t)AddWrapped((int32_t)q->tradeIncomeCurrentYear, price);
        } else {
            const int32_t bonus = AdjustByPercentage(price, 150);
            q->treasury = AddWrapped(q->treasury, bonus);
            q->tradeIncomeCurrentYear = (uint32_t)AddWrapped((int32_t)q->tradeIncomeCurrentYear, bonus);
        }
        if (*loadsHeld > 0x0b) {
            return 1;
        }
        ++c->routeTraded[c->cities[city].routeId * 36 + resource];
        o->recordBought(o->userData, walker, resource);
    }
    return 1;
}
