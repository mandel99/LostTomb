#include "pharaoh/commerce/market_selection.h"
#include "pharaoh/commerce/resource_ids.h"
#include "pharaoh/building/building_state_ids.h"

enum {
    MARKET_ITEMS = 4,
    MARKET_FOOD_LOW = 600,
    MARKET_FOOD_VERY_LOW = 50,
    MARKET_GOODS_FIRST = 8,
    MARKET_GOODS_END = 12,
    MARKET_GOODS_LOW = 100
};

/* The inlined resource switch of the natives: resources 1..8 and
   15, 13, 17, 19 map to slots 0..11; anything else is -1. */
static int32_t market_slot(int32_t resource)
{
    switch (resource) {
    case ResourceGrain: return 0; case ResourceMeat: return 1; case ResourceLettuce: return 2; case ResourceChickpeas: return 3;
    case ResourcePomegranates: return 4; case ResourceFigs: return 5; case ResourceFish: return 6; case ResourceGameMeat: return 7;
    case ResourceBeer: return 8; case ResourcePottery: return 9; case ResourceLinen: return 10; case ResourceLuxuryGoods: return 11;
    default: return -1;
    }
}

static PharaohBuildingTypeRecord *market_building(const PharaohMarketSelectionContext *c,
    int32_t building_id)
{
    return (PharaohBuildingTypeRecord *)(void *)c->buildings + building_id;
}

static int16_t market_stock(const PharaohMarketSelectionContext *c,
    int32_t building_id, int32_t slot)
{
    return market_building(c, building_id)->resource_stock[slot];
}

static void market_fetch(const PharaohMarketSelectionContext *c,
    int32_t building_id, int32_t slot)
{
    market_building(c, building_id)->bazaar_fetch_slot = (uint8_t)slot;
}

/* Complete C translation of Pharaoh.exe 0x004673C0. */
uint8_t pharaoh_market_update_image(const PharaohMarketImageContext *c,
    int32_t building_id)
{
    const PharaohBuildingTypeRecord *b = &c->buildings[building_id];
    if (b->state != BuildingStateInUse) return 0;
    if (c->desirability[b->grid_offset] > 30) {
        pharaoh_map_place_surface_square(c->surface, (uint16_t)building_id,
            b->x, b->y, b->size, b->size, (uint32_t)*c->fancy_image, 8);
        return 1;
    }
    pharaoh_map_place_surface_square(c->surface, (uint16_t)building_id,
        b->x, b->y, b->size, b->size, (uint32_t)*c->normal_image, 8);
    return 0;
}

bool pharaoh_market_list_contains(int32_t item, const int32_t *list,
    size_t item_count)
{
    size_t i;
    for (i = 0; i < item_count; ++i) if (list[i] == item) return true;
    return false;
}

/* Complete C translation of Pharaoh.exe 0x00455E00. */
void pharaoh_market_food_items(const PharaohMarketSelectionContext *c,
    int32_t building_id, const int32_t *counts, int32_t *items)
{
    int32_t n = 0, i;
    items[0] = items[1] = items[2] = items[3] = -1;
    for (i = 0; i < *c->food_count; ++i) {
        int32_t slot;
        if (c->foods[i] == 0) continue;
        slot = market_slot(c->foods[i]);
        if (market_stock(c, building_id, slot) == 0 && counts[slot] != 0) {
            items[n] = slot;
            if (++n >= MARKET_ITEMS) return;
        }
    }
    for (i = 0; i < *c->food_count; ++i) {
        int32_t slot;
        if (c->foods[i] == 0) continue;
        slot = market_slot(c->foods[i]);
        if (counts[slot] != 0 &&
                market_stock(c, building_id, slot) < MARKET_FOOD_LOW &&
                !pharaoh_market_list_contains(slot, items, MARKET_ITEMS)) {
            items[n] = slot;
            if (++n >= MARKET_ITEMS) return;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004561E0. An empty stocked food
   is returned without marking it fetched. */
int32_t pharaoh_market_food_destination(const PharaohMarketSelectionContext *c,
    int32_t building_id, const int32_t *counts, const int32_t *nearest)
{
    int32_t lowest = MARKET_FOOD_VERY_LOW, chosen = -1, i, slot;
    for (i = 0; i < *c->food_count; ++i) {
        if (c->foods[i] == 0) continue;
        slot = market_slot(c->foods[i]);
        if (market_stock(c, building_id, slot) == 0 && counts[slot] != 0)
            return nearest[slot];
    }
    for (i = 0; i < *c->food_count; ++i) {
        if (c->foods[i] == 0) continue;
        slot = market_slot(c->foods[i]);
        if (counts[slot] != 0 && market_stock(c, building_id, slot) < lowest) {
            lowest = market_stock(c, building_id, slot);
            chosen = slot;
        }
    }
    if (chosen == -1) {
        for (i = 0; i < *c->food_count; ++i) {
            if (c->foods[i] == 0) continue;
            slot = market_slot(c->foods[i]);
            if (counts[slot] != 0 &&
                    market_stock(c, building_id, slot) < MARKET_FOOD_LOW)
                chosen = slot;
        }
    }
    for (i = 0; i < *c->food_count; ++i) {
        if (c->foods[i] == 0) continue;
        slot = market_slot(c->foods[i]);
        if (chosen == slot) {
            market_fetch(c, building_id, slot);
            return nearest[slot];
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00456070. */
void pharaoh_market_goods_items(const PharaohMarketSelectionContext *c,
    int32_t building_id, const int32_t *counts, int32_t *items)
{
    int32_t n = 0, slot;
    items[0] = items[1] = items[2] = items[3] = -1;
    for (slot = MARKET_GOODS_FIRST; slot < MARKET_GOODS_END; ++slot)
        if (market_stock(c, building_id, slot) == 0 && counts[slot] != 0)
            items[n++] = slot;
    if (n >= MARKET_ITEMS) return;
    for (slot = MARKET_GOODS_FIRST; slot < MARKET_GOODS_END; ++slot) {
        if (counts[slot] != 0 &&
                market_stock(c, building_id, slot) < MARKET_GOODS_LOW &&
                !pharaoh_market_list_contains(slot, items, MARKET_ITEMS)) {
            items[n] = slot;
            if (++n >= MARKET_ITEMS) return;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004565F0. */
int32_t pharaoh_market_goods_destination(const PharaohMarketSelectionContext *c,
    int32_t building_id, const int32_t *counts, const int32_t *nearest)
{
    int32_t lowest = MARKET_GOODS_LOW, chosen = 0, slot;
    for (slot = MARKET_GOODS_FIRST; slot < MARKET_GOODS_END; ++slot) {
        if (market_stock(c, building_id, slot) == 0 && counts[slot] != 0) {
            market_fetch(c, building_id, slot);
            return nearest[slot];
        }
    }
    for (slot = MARKET_GOODS_FIRST; slot < MARKET_GOODS_END; ++slot) {
        if (counts[slot] != 0 && market_stock(c, building_id, slot) < lowest) {
            lowest = market_stock(c, building_id, slot);
            chosen = slot;
        }
    }
    if (chosen == 0) return 0;
    market_fetch(c, building_id, chosen);
    return nearest[chosen];
}
