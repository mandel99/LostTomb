/* Monthly house food consumption. */
#include "population/HouseFoodConsumption.h"
#include "commerce/ResourceIds.h"

#include <stddef.h>
#include <string.h>

#include "core/PercentageAdjust.h"
#include "building/ModelTypes.h"
#include "building/TypeQueries.h"
#include "scenario/PlayerRecord.h"
#include "building/BuildingStateIds.h"

static ScenarioPlayerRuntime *Player(const HouseFoodContext *c)
{
    return (ScenarioPlayerRuntime *)(void *)c->players + *c->currentPlayer;
}

/* HouseFoodTypes views the house model rows from their foodTypes field (0x0070CDF4). */
static int32_t HouseFoodTypes(const HouseFoodContext *c, int32_t level)
{
    return ((const HouseModel *)(const void *)(c->houseFoodTypes
        - offsetof(HouseModel, foodTypes)) + level)->foodTypes;
}

/* Index -1 addresses the WORD before the inventory, as the native table lookup does. */
static int16_t *HouseStock(BuildingTypeRecord *b, int32_t index)
{
    return index < 0 ? &b->houseStockBeforeInventory : &b->houseInventory[index];
}


static int32_t InventoryIndex(int32_t resource)
{
    if (resource >= 1 && resource <= GameMeat) {
        return resource - 1;
    }
    switch (resource) {
    case Pottery: return 9;
    case Beer: return 8;
    case Linen: return 10;
    case LuxuryGoods: return 11;
    default: return -1;
    }
}

void HouseFoodConsumption(const HouseFoodContext *c,
    const HouseFoodOperations *o)
{
    int32_t rate, total = 0;
    ScenarioPlayerRuntime *p;

    o->rebuildFood(o->userData, *c->currentPlayer);
    p = Player(c);
    p->prosperitySupplyLevel = 0;
    p->nativeValue0020 = 0;
    rate = o->consumptionRate(o->userData, *c->currentPlayer);
    Player(c)->prosperitySupplyLevel = 1;
    for (int32_t id = 1; id <= *c->highestBuilding; ++id) {
        BuildingTypeRecord *b = (BuildingTypeRecord *)(void *)c->buildings + id;
        int32_t types, amount;
        if (b->state != BuildingStateInUse || b->houseSize == 0) {
            continue;
        }
        types = HouseFoodTypes(c, b->subtype);
        amount = AdjustByPercentage(b->housePopulation, rate);
        if (types > 1) {
            amount /= types;
        }
        b->houseFoodVariety = 0;
        if (*c->editorActive != 0) {
            b->houseInventory[0] = (int16_t)amount;
            b->houseFoodVariety = 1;
            Player(c)->foodTypesAvailable = 1;
            continue;
        }
        if (types <= 0) {
            continue;
        }
        for (int32_t i = 0; i < *c->foodCount; ++i) {
            int16_t *slot;
            int16_t stock;
            if (c->foodResources[i] == 0) {
                continue;
            }
            slot = HouseStock(b, InventoryIndex(c->foodResources[i]));
            stock = *slot;
            if (stock >= amount) {
                *slot = (int16_t)(stock - amount);
                total += amount;
                ++b->houseFoodVariety;
            } else if (stock != 0) {
                *slot = 0;
                total += amount;
                ++b->houseFoodVariety;
            }
            p = Player(c);
            if (p->prosperitySupplyLevel < (int32_t)b->houseFoodVariety) {
                p->prosperitySupplyLevel = b->houseFoodVariety;
            }
            if (types <= (int32_t)b->houseFoodVariety) {
                break;
            }
        }
    }
    p = Player(c);
    p->foodConsumedLastMonth = total;
    p->foodProducedLastMonth = p->foodProducedThisMonth;
    p->foodProducedThisMonth = 0;
}
