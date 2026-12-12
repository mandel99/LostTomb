/* Storage yard supplying a trader's exports. */
#include "pharaoh/commerce/export_yard_search.h"
#include "pharaoh/building/building_type_ids.h"

#include "pharaoh/building/type_queries.h"
#include "pharaoh/commerce/storage_queries.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/walker/record_queries.h"

#include <stddef.h>
#include "pharaoh/building/building_state_ids.h"

static const PharaohBuildingTypeRecord *record(const uint8_t *buildings, int32_t id)
{
    return (const PharaohBuildingTypeRecord *)(const void *)buildings + id;
}

static const PharaohBuildingTypeRecord *bld(const PharaohExportYardContext *c, int32_t id)
{
    return record(c->buildings, id);
}

/* The storage record of a yard; storage_policies views its resource states. */
static const PharaohBuildingStorageRecord *storage(const uint8_t *policies,
    const PharaohBuildingTypeRecord *yard)
{
    return (const PharaohBuildingStorageRecord *)(const void *)(policies
        - offsetof(PharaohBuildingStorageRecord, resource_state)) + yard->storage_id;
}

static PharaohScenarioPlayerRuntime *player(uint8_t *players, int32_t index)
{
    return (PharaohScenarioPlayerRuntime *)(void *)players + index;
}

static int32_t get_resource(const PharaohExportYardContext *c)
{
    return player(c->players, *c->current_player)->trade_export_resource;
}

static void set_resource(const PharaohExportYardContext *c, int32_t v)
{
    player(c->players, *c->current_player)->trade_export_resource = v;
}

static void advance_resource(const PharaohExportYardContext *c)
{
    const int32_t next = get_resource(c) + 1;
    set_resource(c, next >= 0x24 ? 1 : next);
}

int32_t pharaoh_export_yard_search(const PharaohExportYardContext *c,
    const PharaohExportYardOperations *o, int32_t x, int32_t y, int32_t trader,
    int32_t region, uint32_t network)
{
    int32_t best = 10000, best_id = 0;
    const PharaohBuildingTypeRecord *b;

    advance_resource(c);
    for (int32_t r = 1; r < 0x24; ++r) {
        c->exportable[r] = o->can_export(o->user_data, *c->current_player, trader, r) != 0;
    }
    for (int32_t i = 1; i < 0x24 && c->exportable[get_resource(c)] == 0; ++i) {
        advance_resource(c);
    }
    if (c->exportable[get_resource(c)] == 0) {
        return 0;
    }
    for (int32_t id = 1; id < 4000; ++id) {
        int32_t score = 0x20, part = id;
        b = bld(c, id);
        if (b->state != BuildingStateInUse || (b->building_type != BuildingStorageYard && b->building_type != BuildingStorageYardUp) || b->has_road_access == 0
                || b->distance_from_entry <= 0 || b->road_network_id != network
                || o->storage_amount(o->user_data, id, get_resource(c)) < 100) {
            continue;
        }
        /* Native walks eight +0x3A links and keeps reading record 0 after a zero link. */
        for (int32_t n = 0; n < 8; ++n) {
            part = bld(c, part)->next_storage_building_id;
            if (part != 0 && bld(c, part)->subtype == get_resource(c)
                    && bld(c, part)->storage_link_amount > 0) {
                --score;
            }
        }
        if (score >= 0x20) {
            continue;
        }
        score += o->distance(o->user_data, b->x, b->y, x, y, region,
            b->distance_from_entry);
        if (score < best) {
            best = score;
            best_id = id;
        }
    }
    b = bld(c, best_id);
    if (b->has_road_access == 1) {
        *c->road_x = b->road_access_x;
        *c->road_y = b->road_access_y;
        return best_id;
    }
    return o->road_access(o->user_data, b->x, b->y, 3) != 0 ? best_id : 0;
}

static int32_t import_resource(const PharaohImportYardContext *c)
{
    return player(c->players, *c->current_player)->trade_import_resource;
}

static void advance_import(const PharaohImportYardContext *c)
{
    const int32_t next = import_resource(c) + 1;
    player(c->players, *c->current_player)->trade_import_resource = next >= 0x24 ? 1 : next;
}

int32_t pharaoh_import_yard_search(const PharaohImportYardContext *c,
    const PharaohImportYardOperations *o, int32_t x, int32_t y, int32_t trader,
    int32_t region, uint32_t network)
{
    int32_t best = 10000, best_id = 0;
    const PharaohBuildingTypeRecord *b;

    advance_import(c);
    for (int32_t r = 1; r < 0x24; ++r) {
        c->importable[r] = o->can_import(o->user_data, *c->current_player, trader, r) != 0;
    }
    for (int32_t i = 1; i < 0x24 && c->importable[import_resource(c)] == 0; ++i) {
        advance_import(c);
    }
    if (c->importable[import_resource(c)] == 0) {
        return 0;
    }
    for (int32_t id = 1; id < 4000; ++id) {
        const int32_t r = import_resource(c);
        int32_t score = 0x20, part = id;
        const PharaohBuildingStorageRecord *slot;
        uint8_t policy;
        int16_t limit;
        b = record(c->buildings, id);
        if (b->state != BuildingStateInUse || (b->building_type != BuildingStorageYard && b->building_type != BuildingStorageYardUp) || b->has_road_access == 0
                || b->distance_from_entry <= 0 || b->road_network_id != network || b->num_workers <= 0) {
            continue;
        }
        slot = storage(c->storage_policies, b);
        policy = slot->resource_state[r];
        if (policy != 0 && policy != 2) {
            continue;
        }
        limit = policy == 0 ? slot->accept_amount[r] : slot->get_amount[r];
        if (o->storage_amount(o->user_data, id, r) >= limit
                || o->import_capacity(o->user_data, id, r, 400) == 0) {
            continue;
        }
        /* Native walks eight +0x3A links; a zero link reads record 0. */
        for (int32_t n = 0; n < 8; ++n) {
            const PharaohBuildingTypeRecord *p;
            part = record(c->buildings, part)->next_storage_building_id;
            p = record(c->buildings, part);
            if (p->subtype == 0) {
                score -= 8;
            }
            if (part != 0 && p->subtype == import_resource(c) && p->storage_link_amount < 400) {
                score -= 4;
            }
        }
        if (score >= 0x20) {
            continue;
        }
        score += o->distance(o->user_data, b->x, b->y, x, y, region,
            b->distance_from_entry);
        if (score < best) {
            best = score;
            best_id = id;
        }
    }
    b = record(c->buildings, best_id);
    if (b->has_road_access == 1) {
        *c->road_x = b->road_access_x;
        *c->road_y = b->road_access_y;
        return best_id;
    }
    return o->road_access(o->user_data, b->x, b->y, 3) != 0 ? best_id : 0;
}

static int32_t trader_rotation(const PharaohTraderYardContext *c)
{
    return player(c->players, *c->current_player)->caravan_import_resource;
}

static void advance_trader_rotation(const PharaohTraderYardContext *c)
{
    int32_t v = trader_rotation(c) + 1;
    if (v > 0x23) {
        v = 1;
    }
    player(c->players, *c->current_player)->caravan_import_resource = v;
}

int32_t pharaoh_trader_yard_search(const PharaohTraderYardContext *c,
    const PharaohTraderYardOperations *o, int32_t walker, int32_t x, int32_t y, int32_t trader,
    int32_t region)
{
    const PharaohWalkerQueryRecord *w = (const PharaohWalkerQueryRecord *)(const void *)c->walkers + walker;
    int32_t best = 10000, best_id = 0, import_count = 0;
    const PharaohBuildingTypeRecord *b;

    for (int32_t r = 1; r < 0x24; ++r) {
        c->exportable[r] = o->can_export(o->user_data, *c->current_player, trader, r) != 0;
        if (w->trade_loads_held > 7) {
            c->exportable[r] = 0;
        }
        c->importable[r] = trader != 0
            && o->can_import(o->user_data, *c->current_player, trader, r) != 0;
        if (w->trade_import_loads > 7) {
            c->importable[r] = 0;
        }
    }
    for (int32_t r = 1; r < 0x24; ++r) {
        if (c->importable[r] == 1) {
            ++import_count;
        }
    }
    for (int32_t id = 1; id < 4000; ++id) {
        const PharaohBuildingStorageRecord *slot;
        int32_t wanted = 0, score = 0x20, part = id;
        b = record(c->buildings, id);
        if (b->state != BuildingStateInUse || (b->building_type != BuildingStorageYard && b->building_type != BuildingStorageYardUp) || b->has_road_access == 0
                || b->distance_from_entry <= 0 || b->num_workers == 0) {
            continue;
        }
        slot = storage(c->storage_policies, b);
        if (o->yard_can_import(o->user_data, walker, w->owner, id, w->trade_city_id) == 0
                && o->yard_can_export(o->user_data, walker, w->owner, id, w->trade_city_id) == 0) {
            continue;
        }
        for (int32_t r = 1; r < 0x24; ++r) {
            const uint8_t policy = slot->resource_state[r];
            if (policy != 1 && policy != 3
                    && o->can_import(o->user_data, *c->current_player, trader, r) != 0) {
                ++wanted;
            }
        }
        for (int32_t n = 0; n < 8; ++n) {
            const PharaohBuildingTypeRecord *p;
            part = record(c->buildings, part)->next_storage_building_id;
            p = record(c->buildings, part);
            if (part != 0 && c->exportable[p->subtype] != 0) {
                score -= 4;
            }
            if (import_count != 0 && wanted != 0 && slot->empty_all == 0) {
                for (int32_t tries = 1;;) {
                    advance_trader_rotation(c);
                    if (slot->resource_state[trader_rotation(c)] != 1 || ++tries >= 0x24) {
                        break;
                    }
                }
                if (slot->resource_state[trader_rotation(c)] != 1) {
                    const int16_t held = p->subtype;
                    if (held == 0) {
                        score -= 0x10;
                    }
                    if (part != 0 && c->importable[held] != 0 && p->storage_link_amount < 400
                            && held == trader_rotation(c)) {
                        score -= 8;
                    }
                }
            }
        }
        if (score >= 0x20) {
            continue;
        }
        score += o->distance(o->user_data, b->x, b->y, x, y, region,
            b->distance_from_entry);
        if (score < best) {
            best = score;
            best_id = id;
        }
    }
    b = record(c->buildings, best_id);
    if (b->has_road_access == 1) {
        *c->road_x = b->road_access_x;
        *c->road_y = b->road_access_y;
        return best_id;
    }
    return o->road_access(o->user_data, b->x, b->y, 3) != 0 ? best_id : 0;
}
