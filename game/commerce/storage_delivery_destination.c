/* Storage yard destination for cart pushers. */
#include "pharaoh/commerce/storage_delivery_destination.h"
#include "pharaoh/commerce/resource_ids.h"
#include "pharaoh/building/building_type_ids.h"

#include <stddef.h>

#include "pharaoh/building/type_queries.h"
#include "pharaoh/commerce/storage_queries.h"
#include "pharaoh/core/percentage_scale.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/building_state_ids.h"

static const PharaohBuildingTypeRecord *bld(const PharaohStorageDestinationContext *c, int32_t id)
{
    return (const PharaohBuildingTypeRecord *)(const void *)c->buildings + id;
}

/* The storage record of a yard or granary; storage_policies views its resource states. */
static const PharaohBuildingStorageRecord *storage(const PharaohStorageDestinationContext *c,
    const PharaohBuildingTypeRecord *b)
{
    return (const PharaohBuildingStorageRecord *)(const void *)(c->storage_policies
        - offsetof(PharaohBuildingStorageRecord, resource_state)) + b->storage_id;
}

static int accepts(const PharaohStorageDestinationContext *c,
    const PharaohStorageDestinationOperations *o, int32_t source, int32_t id, int32_t resource)
{
    const PharaohBuildingTypeRecord *b = bld(c, id);
    const int32_t root = o->follow_link(o->user_data, id);
    const PharaohBuildingTypeRecord *r = bld(c, root);
    const PharaohBuildingStorageRecord *slot = storage(c, r);
    const uint8_t policy = slot->resource_state[resource];
    int16_t limit;

    if (source == root && policy != 2) {
        return 0;
    }
    if (policy != 0 && policy != 2) {
        return 0;
    }
    limit = policy == 0 ? slot->accept_amount[resource] : slot->get_amount[resource];
    if (o->storage_amount(o->user_data, root, resource) >= limit) {
        return 0;
    }
    if (pharaoh_scale_value_to_percent(r->num_workers,
            c->model_workers[(size_t)r->building_type * 10u]).value < 100) {
        ++*c->understaffed;
        return 0;
    }
    if (b->subtype != 0 && (b->subtype != resource || b->storage_link_amount >= 400)) {
        return 0;
    }
    return 1;
}

int32_t pharaoh_storage_delivery_destination(const PharaohStorageDestinationContext *c,
    const PharaohStorageDestinationOperations *o, int32_t source, uint32_t walker,
    int32_t resource, uint32_t network)
{
    int32_t index, selected, root;
    const PharaohBuildingTypeRecord *r;

    *c->candidate_count = 0;
    if (resource == ResourceGold) {
        return 0;
    }
    for (int32_t id = 1; id <= *c->highest_building; ++id) {
        const PharaohBuildingTypeRecord *b = bld(c, id);
        if (b->state != BuildingStateInUse || b->building_type != BuildingStorageRoom || b->has_road_access == 0 || b->distance_from_entry <= 0
                || b->road_network_id != network || !accepts(c, o, source, id, resource)) {
            continue;
        }
        root = o->follow_link(o->user_data, id);
        r = bld(c, root);
        if (r->has_road_access == 1) {
            c->candidate_buildings[*c->candidate_count] = id;
            c->candidate_tiles[*c->candidate_count] = *c->map_grid_start + r->road_access_x
                + r->road_access_y * 0xe4;
            ++*c->candidate_count;
        } else if (o->road_access(o->user_data, r->x, r->y, 3) != 0) {
            c->candidate_buildings[*c->candidate_count] = id;
            c->candidate_tiles[*c->candidate_count] = *c->road_x + *c->road_y * 0xe4
                + *c->map_grid_start;
            ++*c->candidate_count;
        }
    }
    if (*c->candidate_count == 0) {
        return 0;
    }
    index = o->nearest(o->user_data, walker, c->candidate_tiles, *c->candidate_count);
    if (index == 0) {
        return 0;
    }
    selected = c->candidate_buildings[index - 1];
    root = o->follow_link(o->user_data, selected);
    r = bld(c, root);
    *c->road_x = r->road_access_x;
    *c->road_y = r->road_access_y;
    if (r->has_road_access == 1 || o->road_access(o->user_data, r->x, r->y, 3) != 0) {
        return selected;
    }
    return 0;
}

static int granary_accepts(const PharaohStorageDestinationContext *c,
    const PharaohBuildingTypeRecord *b, int32_t resource)
{
    const PharaohBuildingStorageRecord *slot = storage(c, b);
    const uint8_t policy = slot->resource_state[resource];
    const int16_t stock = b->granary_resource_stored[resource];
    int16_t limit;

    if (policy != 0 && policy != 2) {
        return 0;
    }
    limit = policy == 0 ? slot->accept_amount[resource] : slot->get_amount[resource];
    if (stock >= limit) {
        return 0;
    }
    if (b->destination_walker_count >= 1 && limit - b->destination_payload_total - stock <= 0) {
        return 0;
    }
    return b->granary_resource_stored[0] > 99;
}

int32_t pharaoh_food_delivery_destination(const PharaohFoodDestinationContext *c,
    const PharaohFoodDestinationOperations *o, int32_t force, int32_t walker, int32_t resource,
    uint32_t network)
{
    const PharaohStorageDestinationContext *s = &c->base;
    int32_t stop, index, selected;
    PharaohBuildingTypeRecord *b;

    if (*c->editor_active != 0 || resource < 1 || resource > 8) {
        return 0;
    }
    stop = ((const PharaohScenarioPlayerRuntime *)(const void *)c->players
        + *c->current_player)->resource_stockpiled[resource];
    if (stop != 0 && force == 0) {
        return 0;
    }
    *s->candidate_count = 0;
    for (int32_t id = 1; id <= *s->highest_building; ++id) {
        const PharaohBuildingTypeRecord *g = bld(s, id);
        const int16_t type = g->building_type;
        if (g->state != BuildingStateInUse || (type != BuildingGranary && type != BuildingGranaryUp) || g->has_road_access == 0 || g->distance_from_entry <= 0
                || g->road_network_id != network) {
            continue;
        }
        if (pharaoh_scale_value_to_percent(g->num_workers, s->model_workers[(size_t)type * 10u]).value
                < 100) {
            ++*s->understaffed;
            continue;
        }
        if (!granary_accepts(s, g, resource)) {
            continue;
        }
        s->candidate_buildings[*s->candidate_count] = id;
        (void)o->granary_road_access(o->user_data, g->x, g->y);
        s->candidate_tiles[*s->candidate_count] = *s->road_x + *s->road_y * 0xe4 + *s->map_grid_start;
        ++*s->candidate_count;
    }
    if (*s->candidate_count == 0) {
        return 0;
    }
    index = o->nearest(o->user_data, walker, s->candidate_tiles, *s->candidate_count);
    if (index == 0) {
        return 0;
    }
    selected = s->candidate_buildings[index - 1];
    b = (PharaohBuildingTypeRecord *)(void *)c->granaries + selected;
    *s->road_x = b->road_access_x;
    *s->road_y = b->road_access_y;
    if (selected != 0) {
        const int16_t load = (int16_t)((const PharaohWalkerQueryRecord *)(const void *)c->walkers
            + walker)->destination_payload_074;
        ++b->destination_walker_count;
        b->destination_payload_total = (int16_t)(b->destination_payload_total + load);
    }
    return selected;
}
