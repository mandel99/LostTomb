/* Imports unloaded by a trade ship into a storage yard. */
#include "commerce/ShipBuyFromYard.h"

#include <stddef.h>
#include <string.h>
#include "scenario/PlayerRecord.h"
#include "building/BuildingTypeIds.h"


int32_t ShipBuyIntoYard(const ShipBuyContext *c,
    const ShipBuyOperations *o, int32_t yard, int32_t resource, int32_t city,
    int32_t walker)
{
    const int16_t type = c->import->buildings[yard].buildingType;
    int32_t slot, limit, loads;
    int16_t allowed;

    if (type != StorageYard && type != StorageYardUp) {
        return 0;
    }
    slot = c->cities[city].routeId * 36 + resource;
    limit = (o->raAdjust(o->userData, c->routeLimits[slot]) - c->routeTraded[slot]) * 100;
    if (limit >= 400) {
        limit = 400;
    } else if (limit < 0) {
        limit = 0;
    }
    loads = YardImportCapacity(c->import, yard, resource, limit);
    allowed = c->walkers[walker].shipImportBalance;
    if (allowed < 0) {
        loads = allowed + 4;
    }
    if (loads < 4) {
        allowed = (int16_t)(allowed - loads + 4);
        c->walkers[walker].shipImportBalance = allowed;
    }
    if (loads == 0) {
        return 0;
    }
    for (; loads > 0; --loads) {
        ScenarioPlayerRuntime *p;
        int32_t price;
        o->deliver(o->userData, *c->currentPlayer, yard, resource, 100);
        p = (ScenarioPlayerRuntime *)(void *)c->players + *c->currentPlayer;
        price = c->buyPrices[resource * 2];
        p->treasury = (int32_t)((uint32_t)p->treasury - (uint32_t)price);
        p->tradeExpenseCurrentYear += (uint32_t)price;
        ++c->routeTraded[c->cities[city].routeId * 36 + resource];
        o->recordSold(o->userData, walker, resource);
    }
    return 1;
}
