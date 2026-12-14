/* Bazaar source search over granaries and storage yards. */
#include "commerce/MarketStorageSearch.h"
#include "building/BuildingTypeIds.h"

#include <string.h>
#include "scenario/PlayerRecord.h"

#include "commerce/StorageQueries.h"
#include "building/BuildingStateIds.h"
#include "commerce/ResourceIds.h"
#include "commerce/TradeIds.h"

enum {
    Slots = 27,
    SlotSize = 4000,
    StockFull = 20000,
    Range = 40,
    StateRefuse = 1,
       };

/* Native goods tables 0x00457808/0x00457818 and demand table 0x00457894. */
static const int32_t goodsSlot[4] = { 9, 11, 10, 8 };
static const int32_t goodsResource[4] = { Pottery, LuxuryGoods, Linen, Beer };

static int32_t Stockpiled(const MarketStorageSearchContext *c, int32_t resource)
{
    int32_t v;
    v = ((const ScenarioPlayerRuntime *)(const void *)c->players +
        *c->currentPlayer)->resourceStockpiled[resource];
    return v;
}

static int16_t TradeStatusOf(const MarketStorageSearchContext *c, int32_t resource)
{
    int16_t v;
    v = ((const ScenarioPlayerRuntime *)(const void *)c->players +
        *c->currentPlayer)->tradeStatus[resource];
    return v;
}

static int32_t Difference(int32_t a, int32_t b)
{
    return a > b ? a - b : a < b ? b - a : 0;
}

/* Chebyshev distance with the native scratch stores. */
static int Nearby(MarketStorageSearchContext *c, const BuildingTypeRecord *source,
    const BuildingTypeRecord *bazaar)
{
    const int32_t dx = Difference(bazaar->x, source->x);
    int32_t dy;
    *c->distanceX = dx;
    dy = Difference(bazaar->y, source->y);
    *c->distanceY = dy;
    return (dx < dy ? dy : dx) < Range;
}

static void Append(MarketStorageSearchContext *c, int32_t slot, int32_t storageId,
    const BuildingTypeRecord *source)
{
    const int32_t index = slot * SlotSize + c->counts[slot];
    c->storages[index] = storageId;
    c->tiles[index] = *c->gridStart + source->roadAccessX + source->roadAccessY * 228;
    ++c->counts[slot];
}

/* Bazaar inventory stockSlots, demands bazaarSupply, fetch slot
   bazaarFetchSlot; source road access hasRoadAccess. */
static int32_t Inventory(const BuildingTypeRecord *b, int32_t slot)
{
    return b->stockSlots[slot];
}

static int HasRoad(const BuildingTypeRecord *b)
{
    return ((const uint8_t *)b)[0x44] != 0;
}

int32_t MarketFindStorageDestination(MarketStorageSearchContext *c,
    int32_t bazaarId, uint8_t goods, int32_t items[4], uint8_t *routesReady)
{
    BuildingTypeRecord *bazaar = &c->buildings[bazaarId];
    const StorageSourceSlot *own = &c->slots[bazaar->runtimeValueC1];
    MarketSelectionContext selection;
    int32_t result;

    memset(c->counts, 0, Slots * sizeof *c->counts);
    memset(c->tiles, 0, Slots * SlotSize * sizeof *c->tiles);
    memset(c->storages, 0, Slots * SlotSize * sizeof *c->storages);
    memset(c->nearest, 0, Slots * sizeof *c->nearest);
    for (int32_t k = 1; k <= *c->slotCount; ++k) {
        const StorageSourceSlot *s = &c->slots[k];
        const int32_t id = s->buildingId;
        const BuildingTypeRecord *source;

        if (s->inUse == 0 || id == 0) {
            continue;
        }
        source = &c->buildings[id];
        if (source->state != BuildingStateInUse) {
            continue;
        }
        if (source->buildingType == Granary || source->buildingType == GranaryUp) {
            if (*c->kingdomSuppliesGrain != 0 || !HasRoad(source) ||
                    source->distanceFromEntry <= 0 ||
                    source->roadNetworkId != bazaar->roadNetworkId || !Nearby(c, source, bazaar)) {
                continue;
            }
            for (int32_t r = 1; r <= 8; ++r) {
                const int32_t slot = r - 1;
                if (Stockpiled(c, r) == 0 && source->stockSlots[r] != 0 &&
                        own->resourceState[r] != StateRefuse && Inventory(bazaar, slot) < StockFull) {
                    Append(c, slot, id, source);
                }
            }
        } else if (source->buildingType == StorageYard || source->buildingType == StorageYardUp) {
            if (!HasRoad(source) || source->distanceFromEntry <= 0 || !Nearby(c, source, bazaar)) {
                continue;
            }
            for (int32_t r = 1; r <= 8; ++r) {
                const int32_t slot = r - 1;
                int16_t status;
                if (Stockpiled(c, r) != 0 ||
                        StorageyardResourceAmount(c->buildings, id, r) <= 0 ||
                        own->resourceState[r] == StateRefuse || Inventory(bazaar, slot) >= StockFull) {
                    continue;
                }
                status = TradeStatusOf(c, r);
                if (status == TradeStatusImport || status == TradeStatusImportAsNeeded) {
                    Append(c, slot, id, source);
                }
            }
            for (int32_t i = 0; i < 4; ++i) {
                const int32_t slot = goodsSlot[i], r = goodsResource[i];
                if (Stockpiled(c, r) == 0 &&
                        StorageyardResourceAmount(c->buildings, id, r) > 0 &&
                        own->resourceState[r] != StateRefuse && Inventory(bazaar, slot) < StockFull) {
                    Append(c, slot, id, source);
                }
            }
        }
    }
    for (int32_t g = 0; g < 4; ++g) {
        const int16_t demand = bazaar->bazaarSupply[g];
        if (demand > 0) {
            bazaar->bazaarSupply[g] = (int16_t)(demand - 1);
        } else {
            c->counts[goodsSlot[g]] = 0;
        }
    }
    if (*routesReady == 0) {
        for (int32_t slot = 0; slot < Slots; ++slot) {
            if (c->counts[slot] != 0) {
                c->calculateDistances(c->userData, bazaar->roadAccessX, bazaar->roadAccessY);
                *routesReady = 1;
                break;
            }
        }
    }
    for (int32_t slot = 0; slot < Slots; ++slot) {
        const int32_t count = c->counts[slot];
        int32_t nearest = 0, best = 9999;
        if (count == 0) {
            continue;
        }
        for (int32_t i = 0; i < count; ++i) {
            const int32_t d = c->routeDistance[c->tiles[slot * SlotSize + i]];
            if (d > 0 && d < best) {
                best = d;
                nearest = i + 1;
            }
        }
        if (nearest != 0) {
            c->nearest[slot] = BuildingFollowLink(c->buildings,
                c->storages[slot * SlotSize + nearest - 1]);
        } else {
            c->counts[slot] = 0;
        }
    }
    selection.buildings = (uint8_t *)(void *)c->buildings;
    selection.foodCount = c->foodCount;
    selection.foods = c->foods;
    if (goods == 0) {
        MarketFoodItems(&selection, bazaarId, c->counts, items);
        result = MarketFoodDestination(&selection, bazaarId,
            c->counts, c->nearest);
    } else {
        MarketGoodsItems(&selection, bazaarId, c->counts, items);
        result = MarketGoodsDestination(&selection, bazaarId,
            c->counts, c->nearest);
    }
    return result;
}
