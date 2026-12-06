/* Bazaar source search over granaries and storage yards. */
#include "pharaoh/commerce/market_storage_search.h"

#include <string.h>

#include "pharaoh/commerce/storage_queries.h"

enum {
    SLOTS = 27,
    SLOT_SIZE = 4000,
    STOCK_FULL = 20000,
    RANGE = 40,
    PLAYER_BYTES = 0x49d8,
    PLAYER_STOCKPILED = 0x2a88,
    PLAYER_TRADE_STATUS = 0x2826,
    STATE_REFUSE = 1,
    GRANARY = 0x47, GRANARY_UP = 0xbf, YARD = 0x48, YARD_UP = 0xc1
};

/* Native goods tables 0x00457808/0x00457818 and demand table 0x00457894. */
static const int32_t goods_slot[4] = { 9, 11, 10, 8 };
static const int32_t goods_resource[4] = { 0x0d, 0x13, 0x11, 0x0f };

static int16_t word_at(const PharaohBuildingTypeRecord *b, size_t offset)
{
    int16_t v;
    memcpy(&v, (const uint8_t *)b + offset, sizeof v);
    return v;
}

static void set_word(PharaohBuildingTypeRecord *b, size_t offset, int16_t v)
{
    memcpy((uint8_t *)b + offset, &v, sizeof v);
}

static int32_t stockpiled(const PharaohMarketStorageSearchContext *c, int32_t resource)
{
    int32_t v;
    memcpy(&v, c->players + (size_t)*c->current_player * PLAYER_BYTES + PLAYER_STOCKPILED +
        (size_t)resource * 4u, sizeof v);
    return v;
}

static int16_t trade_status(const PharaohMarketStorageSearchContext *c, int32_t resource)
{
    int16_t v;
    memcpy(&v, c->players + (size_t)*c->current_player * PLAYER_BYTES + PLAYER_TRADE_STATUS +
        (size_t)resource * 2u, sizeof v);
    return v;
}

static int32_t difference(int32_t a, int32_t b)
{
    return a > b ? a - b : a < b ? b - a : 0;
}

/* Chebyshev distance with the native scratch stores. */
static int nearby(PharaohMarketStorageSearchContext *c, const PharaohBuildingTypeRecord *source,
    const PharaohBuildingTypeRecord *bazaar)
{
    const int32_t dx = difference(bazaar->x, source->x);
    int32_t dy;
    *c->distance_x = dx;
    dy = difference(bazaar->y, source->y);
    *c->distance_y = dy;
    return (dx < dy ? dy : dx) < RANGE;
}

static void append(PharaohMarketStorageSearchContext *c, int32_t slot, int32_t storage_id,
    const PharaohBuildingTypeRecord *source)
{
    const int32_t index = slot * SLOT_SIZE + c->counts[slot];
    c->storages[index] = storage_id;
    c->tiles[index] = *c->grid_start + source->road_access_x + source->road_access_y * 228;
    ++c->counts[slot];
}

/* Bazaar inventory WORDs at +0x56, demands at +0x9E, fetch slot BYTE +0xAC;
   source road access BYTE +0x44. */
static int32_t inventory(const PharaohBuildingTypeRecord *b, int32_t slot)
{
    return word_at(b, 0x56 + (size_t)slot * 2u);
}

static int has_road(const PharaohBuildingTypeRecord *b)
{
    return ((const uint8_t *)b)[0x44] != 0;
}

int32_t pharaoh_market_find_storage_destination(PharaohMarketStorageSearchContext *c,
    int32_t bazaar_id, uint8_t goods, int32_t items[4], uint8_t *routes_ready)
{
    PharaohBuildingTypeRecord *bazaar = &c->buildings[bazaar_id];
    const PharaohStorageSourceSlot *own = &c->slots[bazaar->runtime_value_c1];
    PharaohMarket market;
    int32_t result;

    memset(c->counts, 0, SLOTS * sizeof *c->counts);
    memset(c->tiles, 0, SLOTS * SLOT_SIZE * sizeof *c->tiles);
    memset(c->storages, 0, SLOTS * SLOT_SIZE * sizeof *c->storages);
    memset(c->nearest, 0, SLOTS * sizeof *c->nearest);
    for (int32_t k = 1; k <= *c->slot_count; ++k) {
        const PharaohStorageSourceSlot *s = &c->slots[k];
        const int32_t id = s->building_id;
        const PharaohBuildingTypeRecord *source;

        if (s->in_use == 0 || id == 0) {
            continue;
        }
        source = &c->buildings[id];
        if (source->state != 1) {
            continue;
        }
        if (source->building_type == GRANARY || source->building_type == GRANARY_UP) {
            if (*c->kingdom_supplies_grain != 0 || !has_road(source) ||
                    source->distance_from_entry <= 0 ||
                    source->road_network_id != bazaar->road_network_id || !nearby(c, source, bazaar)) {
                continue;
            }
            for (int32_t r = 1; r <= 8; ++r) {
                const int32_t slot = r - 1;
                if (stockpiled(c, r) == 0 && word_at(source, 0x56 + (size_t)r * 2u) != 0 &&
                        own->resource_state[r] != STATE_REFUSE && inventory(bazaar, slot) < STOCK_FULL) {
                    append(c, slot, id, source);
                }
            }
        } else if (source->building_type == YARD || source->building_type == YARD_UP) {
            if (!has_road(source) || source->distance_from_entry <= 0 || !nearby(c, source, bazaar)) {
                continue;
            }
            for (int32_t r = 1; r <= 8; ++r) {
                const int32_t slot = r - 1;
                int16_t status;
                if (stockpiled(c, r) != 0 ||
                        pharaoh_storageyard_resource_amount(c->buildings, id, r) <= 0 ||
                        own->resource_state[r] == STATE_REFUSE || inventory(bazaar, slot) >= STOCK_FULL) {
                    continue;
                }
                status = trade_status(c, r);
                if (status == 1 || status == 3) {
                    append(c, slot, id, source);
                }
            }
            for (int32_t i = 0; i < 4; ++i) {
                const int32_t slot = goods_slot[i], r = goods_resource[i];
                if (stockpiled(c, r) == 0 &&
                        pharaoh_storageyard_resource_amount(c->buildings, id, r) > 0 &&
                        own->resource_state[r] != STATE_REFUSE && inventory(bazaar, slot) < STOCK_FULL) {
                    append(c, slot, id, source);
                }
            }
        }
    }
    for (int32_t g = 0; g < 4; ++g) {
        const int16_t demand = word_at(bazaar, 0x9e + (size_t)g * 2u);
        if (demand > 0) {
            set_word(bazaar, 0x9e + (size_t)g * 2u, (int16_t)(demand - 1));
        } else {
            c->counts[goods_slot[g]] = 0;
        }
    }
    if (*routes_ready == 0) {
        for (int32_t slot = 0; slot < SLOTS; ++slot) {
            if (c->counts[slot] != 0) {
                c->calculate_distances(c->user_data, bazaar->road_access_x, bazaar->road_access_y);
                *routes_ready = 1;
                break;
            }
        }
    }
    for (int32_t slot = 0; slot < SLOTS; ++slot) {
        const int32_t count = c->counts[slot];
        int32_t nearest = 0, best = 9999;
        if (count == 0) {
            continue;
        }
        for (int32_t i = 0; i < count; ++i) {
            const int32_t d = c->route_distance[c->tiles[slot * SLOT_SIZE + i]];
            if (d > 0 && d < best) {
                best = d;
                nearest = i + 1;
            }
        }
        if (nearest != 0) {
            c->nearest[slot] = pharaoh_building_follow_link(c->buildings,
                c->storages[slot * SLOT_SIZE + nearest - 1]);
        } else {
            c->counts[slot] = 0;
        }
    }
    market.inventory = (int16_t *)(void *)((uint8_t *)bazaar + 0x56);
    market.inventory_count = SLOTS;
    market.fetch_inventory_id = ((const uint8_t *)bazaar)[0xac];
    if (goods == 0) {
        pharaoh_market_food_items(&market, c->rules, c->foods, c->food_count, c->counts, items);
        result = pharaoh_market_food_destination(&market, c->rules, c->foods, c->food_count,
            c->counts, c->nearest);
    } else {
        pharaoh_market_goods_items(&market, c->rules, c->counts, items);
        result = pharaoh_market_goods_destination(&market, c->rules, c->counts, c->nearest);
    }
    ((uint8_t *)bazaar)[0xac] = market.fetch_inventory_id;
    return result;
}
