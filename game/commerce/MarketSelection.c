#include "map/TerrainFlags.h"
#include "commerce/MarketSelection.h"
#include "commerce/ResourceIds.h"
#include "building/BuildingStateIds.h"

enum {
    MarketItems = 4,
    MarketFoodLow = 600,
    MarketFoodVeryLow = 50,
    MarketGoodsFirst = 8,
    MarketGoodsEnd = 12,
    MarketGoodsLow = 100
};

/* The inlined resource switch of the natives: resources 1..8 and
   15, 13, 17, 19 map to slots 0..11; anything else is -1. */
static int32_t MarketSlot(int32_t resource)
{
    switch (resource) {
    case Grain: return 0; case Meat: return 1; case Lettuce: return 2; case Chickpeas: return 3;
    case Pomegranates: return 4; case Figs: return 5; case Fish: return 6; case GameMeat: return 7;
    case Beer: return 8; case Pottery: return 9; case Linen: return 10; case LuxuryGoods: return 11;
    default: return -1;
    }
}

static BuildingRecord *MarketBuilding(const MarketSelectionContext *c,
    int32_t buildingId)
{
    return c->buildings + buildingId;
}

static int16_t MarketStock(const MarketSelectionContext *c,
    int32_t buildingId, int32_t slot)
{
    return MarketBuilding(c, buildingId)->resourceStock[slot];
}

static void MarketFetch(const MarketSelectionContext *c,
    int32_t buildingId, int32_t slot)
{
    MarketBuilding(c, buildingId)->bazaarFetchSlot = (uint8_t)slot;
}

/* Complete C translation of Pharaoh.exe 0x004673C0. */
uint8_t MarketUpdateImage(const MarketImageContext *c,
    int32_t buildingId)
{
    const BuildingRecord *b = &c->buildings[buildingId];
    if (b->state != BuildingStateInUse) return 0;
    if (c->desirability[b->gridOffset] > 30) {
        MapPlaceSurfaceSquare(c->surface, (uint16_t)buildingId,
            b->x, b->y, b->size, b->size, (uint32_t)*c->fancyImage, TerrainFlagBuilding);
        return 1;
    }
    MapPlaceSurfaceSquare(c->surface, (uint16_t)buildingId,
        b->x, b->y, b->size, b->size, (uint32_t)*c->normalImage, TerrainFlagBuilding);
    return 0;
}

bool MarketListContains(int32_t item, const int32_t *list,
    size_t itemCount)
{
    size_t i;
    for (i = 0; i < itemCount; ++i) if (list[i] == item) return true;
    return false;
}

/* Complete C translation of Pharaoh.exe 0x00455E00. */
void MarketFoodItems(const MarketSelectionContext *c,
    int32_t buildingId, const int32_t *counts, int32_t *items)
{
    int32_t n = 0, i;
    items[0] = items[1] = items[2] = items[3] = -1;
    for (i = 0; i < *c->foodCount; ++i) {
        int32_t slot;
        if (c->foods[i] == 0) continue;
        slot = MarketSlot(c->foods[i]);
        if (MarketStock(c, buildingId, slot) == 0 && counts[slot] != 0) {
            items[n] = slot;
            if (++n >= MarketItems) return;
        }
    }
    for (i = 0; i < *c->foodCount; ++i) {
        int32_t slot;
        if (c->foods[i] == 0) continue;
        slot = MarketSlot(c->foods[i]);
        if (counts[slot] != 0 &&
                MarketStock(c, buildingId, slot) < MarketFoodLow &&
                !MarketListContains(slot, items, MarketItems)) {
            items[n] = slot;
            if (++n >= MarketItems) return;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004561E0. An empty stocked food
   is returned without marking it fetched. */
int32_t MarketFoodDestination(const MarketSelectionContext *c,
    int32_t buildingId, const int32_t *counts, const int32_t *nearest)
{
    int32_t lowest = MarketFoodVeryLow, chosen = -1, i, slot;
    for (i = 0; i < *c->foodCount; ++i) {
        if (c->foods[i] == 0) continue;
        slot = MarketSlot(c->foods[i]);
        if (MarketStock(c, buildingId, slot) == 0 && counts[slot] != 0)
            return nearest[slot];
    }
    for (i = 0; i < *c->foodCount; ++i) {
        if (c->foods[i] == 0) continue;
        slot = MarketSlot(c->foods[i]);
        if (counts[slot] != 0 && MarketStock(c, buildingId, slot) < lowest) {
            lowest = MarketStock(c, buildingId, slot);
            chosen = slot;
        }
    }
    if (chosen == -1) {
        for (i = 0; i < *c->foodCount; ++i) {
            if (c->foods[i] == 0) continue;
            slot = MarketSlot(c->foods[i]);
            if (counts[slot] != 0 &&
                    MarketStock(c, buildingId, slot) < MarketFoodLow)
                chosen = slot;
        }
    }
    for (i = 0; i < *c->foodCount; ++i) {
        if (c->foods[i] == 0) continue;
        slot = MarketSlot(c->foods[i]);
        if (chosen == slot) {
            MarketFetch(c, buildingId, slot);
            return nearest[slot];
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00456070. */
void MarketGoodsItems(const MarketSelectionContext *c,
    int32_t buildingId, const int32_t *counts, int32_t *items)
{
    int32_t n = 0, slot;
    items[0] = items[1] = items[2] = items[3] = -1;
    for (slot = MarketGoodsFirst; slot < MarketGoodsEnd; ++slot)
        if (MarketStock(c, buildingId, slot) == 0 && counts[slot] != 0)
            items[n++] = slot;
    if (n >= MarketItems) return;
    for (slot = MarketGoodsFirst; slot < MarketGoodsEnd; ++slot) {
        if (counts[slot] != 0 &&
                MarketStock(c, buildingId, slot) < MarketGoodsLow &&
                !MarketListContains(slot, items, MarketItems)) {
            items[n] = slot;
            if (++n >= MarketItems) return;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004565F0. */
int32_t MarketGoodsDestination(const MarketSelectionContext *c,
    int32_t buildingId, const int32_t *counts, const int32_t *nearest)
{
    int32_t lowest = MarketGoodsLow, chosen = 0, slot;
    for (slot = MarketGoodsFirst; slot < MarketGoodsEnd; ++slot) {
        if (MarketStock(c, buildingId, slot) == 0 && counts[slot] != 0) {
            MarketFetch(c, buildingId, slot);
            return nearest[slot];
        }
    }
    for (slot = MarketGoodsFirst; slot < MarketGoodsEnd; ++slot) {
        if (counts[slot] != 0 && MarketStock(c, buildingId, slot) < lowest) {
            lowest = MarketStock(c, buildingId, slot);
            chosen = slot;
        }
    }
    if (chosen == 0) return 0;
    MarketFetch(c, buildingId, chosen);
    return nearest[chosen];
}
