/* Bazaar buyer source lists. */
#include "pharaoh/commerce/bazaar_sources.h"

#include "pharaoh/building/type_queries.h"
#include "pharaoh/commerce/storage_source.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/building_type_ids.h"

#include <stddef.h>
#include <string.h>
#include "pharaoh/building/building_state_ids.h"

static const int32_t luxury_index[4] = {9, 11, 10, 8};
static const int32_t luxury_resource[4] = {13, 19, 17, 15};

static PharaohBuildingTypeRecord *bld(const PharaohBazaarSourceContext *c, int32_t id)
{
    return (PharaohBuildingTypeRecord *)(void *)c->buildings + id;
}

static const PharaohStorageSourceSlot *storage_slot(const PharaohBazaarSourceContext *c, int32_t slot)
{
    return (const PharaohStorageSourceSlot *)(const void *)c->storages + slot;
}

static int nearby(const PharaohBazaarSourceContext *c, const PharaohBuildingTypeRecord *source,
    const PharaohBuildingTypeRecord *target)
{
    int32_t dx = source->x - target->x;
    int32_t dy = source->y - target->y;
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    *c->distance_x = dx;
    *c->distance_y = dy;
    return (dx > dy ? dx : dy) < 40;
}

static void append(const PharaohBazaarSourceContext *c, int32_t index, int32_t id,
    const PharaohBuildingTypeRecord *source)
{
    const int32_t n = c->counts[index];
    c->sources[index][n] = id;
    c->tiles[index][n] = *c->map_grid_start + source->road_access_x + source->road_access_y * 0xe4;
    c->counts[index] = n + 1;
}

static const PharaohScenarioPlayerRuntime *player(const PharaohBazaarSourceContext *c)
{
    return (const PharaohScenarioPlayerRuntime *)(const void *)c->players + *c->current_player;
}

void pharaoh_bazaar_find_sources(const PharaohBazaarSourceContext *c,
    const PharaohBazaarSourceOperations *o, int32_t walker, int32_t building)
{
    PharaohBuildingTypeRecord *target = bld(c, building);
    const PharaohStorageSourceSlot *profile = storage_slot(c, target->storage_id);
    PharaohBuildingTypeRecord *home;

    memset(c->counts, 0, 27u * sizeof *c->counts);
    memset(c->tiles, 0, 27u * sizeof *c->tiles);
    memset(c->sources, 0, 27u * sizeof *c->sources);
    memset(c->selected, 0, 27u * sizeof *c->selected);
    for (int32_t store = 1; store <= *c->storage_count; ++store) {
        const PharaohStorageSourceSlot *s = storage_slot(c, store);
        const int32_t id = s->building_id;
        const PharaohBuildingTypeRecord *source;
        int16_t kind;
        if (s->in_use == 0 || id == 0) {
            continue;
        }
        source = bld(c, id);
        if (source->state != BuildingStateInUse) {
            continue;
        }
        kind = source->building_type;
        if (kind == BuildingGranary || kind == BuildingGranaryUp) {
            if (*c->editor_active != 0 || source->has_road_access == 0 || source->distance_from_entry <= 0
                    || source->road_network_id != target->road_network_id || !nearby(c, source, target)) {
                continue;
            }
            for (int32_t r = 1; r <= 8; ++r) {
                if (source->granary_resource_stored[r] != 0 && profile->resource_state[r] != 1
                        && target->resource_stock[r - 1] < 20000) {
                    append(c, r - 1, id, source);
                }
            }
        } else if (kind == BuildingStorageYard || kind == BuildingStorageYardUp) {
            if (source->has_road_access == 0 || source->distance_from_entry <= 0 || !nearby(c, source, target)) {
                continue;
            }
            for (int32_t r = 1; r <= 8; ++r) {
                int16_t trade;
                if (player(c)->resource_stockpiled[r] != 0 || o->storage_amount(o->user_data, id, r) <= 0) {
                    continue;
                }
                if (profile->resource_state[r] == 1 || target->resource_stock[r - 1] >= 20000) {
                    continue;
                }
                trade = player(c)->trade_status[r];
                if (trade == 1 || trade == 3) {
                    append(c, r - 1, id, source);
                }
            }
            for (int32_t i = 0; i < 4; ++i) {
                const int32_t index = luxury_index[i], r = luxury_resource[i];
                if (player(c)->resource_stockpiled[r] != 0 || o->storage_amount(o->user_data, id, r) <= 0) {
                    continue;
                }
                if (profile->resource_state[r] != 1
                        && target->resource_stock[index] < 20000) {
                    append(c, index, id, source);
                }
            }
        }
    }
    for (int32_t index = 0; index < 27; ++index) {
        int32_t pick;
        if (c->counts[index] == 0) {
            continue;
        }
        pick = o->nearest_tile(o->user_data, target->road_access_x, target->road_access_y,
            c->tiles[index], c->counts[index]);
        if (pick != 0) {
            c->selected[index] = o->follow_link(o->user_data, c->sources[index][pick - 1]);
        }
    }
    home = bld(c, ((const PharaohWalkerQueryRecord *)(const void *)c->walkers + walker)->building_id);
    for (int32_t i = 0; i < 4; ++i) {
        const int16_t left = home->bazaar_supply[i];
        if (left > 0) {
            home->bazaar_supply[i] = (int16_t)(left - 1);
        } else {
            c->counts[luxury_index[i]] = 0;
            c->selected[luxury_index[i]] = 0;
        }
    }
}
