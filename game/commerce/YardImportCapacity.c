/* Storage yard import capacity. */
#include "commerce/YardImportCapacity.h"

#include <stddef.h>
#include <string.h>

#include "commerce/StorageQueries.h"
#include "scenario/PlayerRecord.h"
#include "building/BuildingTypeIds.h"
#include "commerce/TradeIds.h"

static const ScenarioPlayerRuntime *Player(const YardImportContext *c)
{
    return (const ScenarioPlayerRuntime *)(const void *)c->players + *c->currentPlayer;
}

int32_t YardImportCapacity(const YardImportContext *c, int32_t yard,
    int32_t resource, int32_t amount)
{
    const int16_t type = c->buildings[yard].buildingType;
    int32_t stored = 0, part = yard, room;

    if (type != StorageYard && type != StorageYardUp) {
        return 0;
    }
    (void)StorageyardResourceAmount(c->buildings, yard, resource);
    if (CityUndoStorageLimitExceeded(c->buildings, c->storages, yard, 0, resource) != 0 ||
            CityUndoStorageLimitExceeded(c->buildings, c->storages, yard, amount,
                resource) != 0) {
        return 0;
    }
    for (int32_t i = 0; i < 8; ++i) {
        part = c->buildings[part].nextPartBuildingId;
        if (c->buildings[part].storageLinkAmount > 0) {
            stored += c->buildings[part].storageLinkAmount;
        }
    }
    room = 0xc80 - stored;
    if (room <= amount) {
        amount = room;
        if (room < 100) {
            return 0;
        }
    }
    amount /= 100;
    if (Player(c)->tradeStatus[resource] == TradeStatusImport) {
        const int32_t traded = (int32_t)Player(c)->resourcesStored[resource];
        const int32_t quota = Player(c)->tradeAmountHundreds[resource] * 100;
        if (quota <= traded + amount * 100) {
            return traded < quota ? (quota - traded) / 100 : 0;
        }
    } else {
        const int32_t limit = c->importLimits[resource];
        const int32_t traded = (int32_t)Player(c)->resourcesStored[resource];
        if (limit <= traded + amount * 100) {
            if (limit <= traded) {
                return 0;
            }
            amount = (limit - traded) / 100;
        }
    }
    return amount;
}
