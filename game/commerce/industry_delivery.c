/* Raw material deliveries to workshops and monuments. */
#include "pharaoh/commerce/industry_delivery.h"
#include "pharaoh/commerce/resource_ids.h"
#include "pharaoh/building/building_type_ids.h"

#include "pharaoh/core/percentage_scale.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/commerce/storage_queries.h"
#include "pharaoh/scenario/player_record.h"

#include <stddef.h>
#include "pharaoh/building/building_state_ids.h"


int32_t pharaoh_industry_material_type(int32_t resource)
{
    static const int8_t types[35] = {
        -1, -1, 21, -1, -1, -1, -1, -1, 22, 13, 8, 5, 7, 24, 9, 19, 1, 16, 10, -1,
        4, 15, 11, 12, 3, 6, -1, -1, 14, 17, 18, 23, 20, 25, 26
    };
    return (uint32_t)resource < 35u ? types[resource] : -1;
}

int32_t pharaoh_industry_material_resource(int32_t type)
{
    static const int8_t resources[27] = {
        -1, 16, -1, 24, 20, 11, 25, 12, 10, 14, 18, 22, 23, 9, 28, 21, 17, 29, 30, -1,
        32, 2, 8, 31, 13, 33, 34
    };
    return (uint32_t)type < 27u ? resources[type] : -1;
}

int32_t pharaoh_industry_capacity(int32_t building_type)
{
    switch (building_type) {
    case BuildingSenetHouse: case BuildingScribalSchool: return 300;
    case BuildingMortuary: case BuildingLibrary: return 500;
    case BuildingVillagePalace: case BuildingTownPalace: case BuildingTaxCollector: case BuildingTaxCollectorUp: case BuildingCourthouse: case BuildingVillagePalaceUp: case BuildingTownPalaceUp: case BuildingCityPalace:
        return 100000;
    default: return 200;
    }
}

int pharaoh_industry_accepts_goods(int32_t building_type)
{
    if (building_type >= BuildingBrewery && building_type <= BuildingPotter) {
        return 1;
    }
    switch (building_type) {
    case BuildingSenetHouse: case BuildingMortuary: case BuildingScribalSchool: case BuildingLibrary: case BuildingShipwright: case BuildingCarpentersGuild: case BuildingBricklayersGuild: case BuildingVillagePalaceUp:
    case BuildingTownPalaceUp: case BuildingCityPalace: case BuildingCattleRanch: case BuildingPapyrusMaker: case BuildingBrickworks: case BuildingChariotMaker: case BuildingZoo: case BuildingArtisansGuild:
    case BuildingLampMaker: case BuildingPaintMaker:
        return 1;
    default:
        return 0;
    }
}

static const PharaohScenarioPlayerRuntime *delivery_player(const PharaohIndustryDeliveryContext *c)
{
    return (const PharaohScenarioPlayerRuntime *)(const void *)c->players + *c->current_player;
}

static PharaohBuildingTypeRecord *delivery_building(const PharaohIndustryDeliveryContext *c, int32_t id)
{
    return (PharaohBuildingTypeRecord *)(void *)c->buildings + id;
}

static int32_t player_stop(const PharaohIndustryDeliveryContext *c, int32_t resource)
{
    return delivery_player(c)->resource_stockpiled[resource];
}

int32_t pharaoh_industry_delivery_destination(const PharaohIndustryDeliveryContext *c,
    const PharaohIndustryDeliveryOperations *o, uint32_t walker, int32_t resource,
    uint32_t network)
{
    int32_t best_stock = 10000, best_pending = 10000, index, selected, type;
    PharaohBuildingTypeRecord *b;

    if (player_stop(c, resource) != 0) {
        return 0;
    }
    type = pharaoh_industry_material_type(resource);
    if (type < 0) {
        return 0;
    }
    *c->candidate_count = 0;
    for (int32_t id = 1; id <= *c->highest_building; ++id) {
        int32_t kind, stock, pending, limit;
        b = delivery_building(c, id);
        if (b->state != BuildingStateInUse || o->resource_blocked(o->user_data, id) != 0) {
            continue;
        }
        kind = b->building_type;
        if (!pharaoh_industry_accepts_goods(kind) || b->has_road_access == 0 || b->distance_from_entry <= 0
                || (b->subtype != type && b->secondary_resource_model != type) || b->road_network_id != network) {
            continue;
        }
        if ((kind == BuildingVillagePalaceUp || kind == BuildingTownPalaceUp || kind == BuildingCityPalace) && b->num_workers == 0) {
            continue;
        }
        if (b->secondary_resource_model != 0 && b->secondary_resource_model == type) {
            stock = b->secondary_input_stock;
            pending = b->destination_payload_total;
        } else {
            stock = b->storage_link_amount;
            pending = b->destination_walker_count;
        }
        limit = pharaoh_industry_capacity(kind);
        if (stock + 100 > limit || (pending > 0 && limit - pending * 100 - stock <= 0)) {
            continue;
        }
        if (pending > best_pending || stock > best_stock) {
            continue;
        }
        if (stock < best_stock) {
            *c->candidate_count = 0;
            best_stock = stock;
            best_pending = pending;
        }
        c->candidate_buildings[*c->candidate_count] = id;
        c->candidate_tiles[*c->candidate_count] = *c->map_grid_start + b->road_access_x + b->road_access_y * 0xe4;
        ++*c->candidate_count;
    }
    index = o->nearest(o->user_data, walker, c->candidate_tiles, *c->candidate_count);
    selected = index != 0 ? c->candidate_buildings[index - 1] : 0;
    b = delivery_building(c, selected);
    *c->road_x = b->road_access_x;
    *c->road_y = b->road_access_y;
    if (selected != 0) {
        if (b->building_type == BuildingBrickworks && resource == pharaoh_industry_material_resource(b->secondary_resource_model)) {
            ++b->destination_payload_total;
        } else {
            ++b->destination_walker_count;
        }
    }
    return selected;
}

int32_t pharaoh_industry_monument_destination(const PharaohIndustryDeliveryContext *c,
    const PharaohIndustryDeliveryOperations *o, uint32_t unused_walker, uint32_t unused,
    int32_t resource, uint32_t network)
{
    int32_t selected, stock, pending, type;
    PharaohBuildingTypeRecord *b;

    (void)unused_walker;
    (void)unused;
    selected = (int32_t)delivery_player(c)->monument_site_building_id;
    b = delivery_building(c, selected);
    type = pharaoh_industry_material_type(resource);
    if (resource != ResourceWeapons && resource != ResourceChariots) {
        return 0;
    }
    if (player_stop(c, resource) != 0 || *c->workshop_count <= 0) {
        return 0;
    }
    if (b->subtype == type) {
        stock = b->storage_link_amount;
        if (stock >= pharaoh_industry_capacity(b->building_type)) {
            return 0;
        }
        pending = b->destination_walker_count;
        if (pending > 0 && pharaoh_industry_capacity(b->building_type) - pending * 100 - stock <= 0) {
            return 0;
        }
    }
    if (b->secondary_resource_model == type) {
        stock = b->secondary_input_stock;
        if (stock >= pharaoh_industry_capacity(b->building_type)) {
            return 0;
        }
        pending = b->destination_payload_total;
        if (pending > 0 && pharaoh_industry_capacity(b->building_type) - pending * 100 - stock <= 0) {
            return 0;
        }
    }
    if (*c->monument_sites <= 0
            || o->road_access(o->user_data, b->x, b->y, b->size) == 0
            || b->road_network_id != network) {
        return 0;
    }
    if (b->subtype == type) {
        ++b->destination_walker_count;
    }
    if (b->secondary_resource_model == type) {
        ++b->destination_payload_total;
    }
    return selected;
}

static const PharaohBuildingTypeRecord *yard_bld(const PharaohYardDispatchContext *c, int32_t id)
{
    return (const PharaohBuildingTypeRecord *)(const void *)c->buildings + id;
}

static const PharaohScenarioPlayerRuntime *yard_player(const PharaohYardDispatchContext *c)
{
    return (const PharaohScenarioPlayerRuntime *)(const void *)c->players + *c->current_player;
}

/* The yard's storage record; storage_policies views its resource states. */
static const PharaohBuildingStorageRecord *yard_storage(const PharaohYardDispatchContext *c,
    const PharaohBuildingTypeRecord *yard)
{
    return (const PharaohBuildingStorageRecord *)(const void *)(c->storage_policies
        - offsetof(PharaohBuildingStorageRecord, resource_state)) + yard->storage_id;
}

static int32_t yard_stop(const PharaohYardDispatchContext *c, int32_t resource)
{
    return yard_player(c)->resource_stockpiled[resource];
}

/* First of the yard's eight +0x3A parts holding `resource` without a stop. */
static int part_holds(const PharaohYardDispatchContext *c, int32_t yard, int32_t resource)
{
    int32_t part = yard;
    for (int32_t i = 0; i < 8; ++i) {
        const PharaohBuildingTypeRecord *p;
        part = yard_bld(c, part)->next_storage_building_id;
        p = yard_bld(c, part);
        if (part > 0 && p->storage_link_amount > 0 && yard_stop(c, p->subtype) == 0
                && p->subtype == resource) {
            return 1;
        }
    }
    return 0;
}

int32_t pharaoh_storage_yard_dispatch(const PharaohYardDispatchContext *c,
    const PharaohYardDispatchOperations *o, int32_t yard, int32_t gather)
{
    const PharaohBuildingTypeRecord *y = yard_bld(c, yard);
    const PharaohBuildingStorageRecord *storage = yard_storage(c, y);
    const uint8_t network = c->road_networks[y->road_access_y * 0xe4 + *c->map_grid_start + y->road_access_x];
    int32_t part;

    if (pharaoh_scale_value_to_percent(y->num_workers,
            c->model_workers[(size_t)y->building_type * 10u]).value < 0x32) {
        return -1;
    }
    if (gather != 0) {
        for (int32_t r = 1; r < 0x24; ++r) {
            int16_t limit;
            if (storage->resource_state[r] != 2 || yard_stop(c, r) != 0) {
                continue;
            }
            limit = storage->get_amount[r];
            if (o->storage_amount(o->user_data, yard, r) <= limit) {
                *c->gather_resource = r;
                return 0;
            }
        }
    }
    if (*c->workshop_count > 0 && *c->monument_sites != 0) {
        int32_t site;
        const PharaohBuildingTypeRecord *m;
        site = (int32_t)yard_player(c)->monument_site_building_id;
        m = yard_bld(c, site);
        if (y->road_network_id == m->road_network_id) {
            const int16_t first = m->storage_link_amount, second = m->secondary_input_stock;
            const int32_t cap = pharaoh_industry_capacity(m->building_type);
            if (second < first) {
                if (second + m->destination_payload_total * 100 < cap && part_holds(c, yard, 0x1c)) {
                    return 0x1c;
                }
                if (first + m->destination_walker_count * 100 < cap && part_holds(c, yard, 10)) {
                    return 10;
                }
            } else {
                if (first + m->destination_walker_count * 100 < cap && part_holds(c, yard, 10)) {
                    return 10;
                }
                if (second + m->destination_payload_total * 100 < cap && part_holds(c, yard, 0x1c)) {
                    return 0x1c;
                }
            }
        }
    }
    for (int32_t id = 1; id <= *c->highest_building; ++id) {
        const PharaohBuildingTypeRecord *b = yard_bld(c, id);
        const int16_t kind = b->building_type;
        const int32_t cap = pharaoh_industry_capacity(kind);
        if (b->state == BuildingStateUnused || b->num_workers == 0 || !pharaoh_industry_accepts_goods(kind)
                || o->resource_blocked(o->user_data, id) != 0) {
            continue;
        }
        part = yard;
        for (int32_t i = 0; i < 8; ++i) {
            const PharaohBuildingTypeRecord *p;
            int32_t resource, type, demand;
            part = yard_bld(c, part)->next_storage_building_id;
            p = yard_bld(c, part);
            if (part <= 0 || p->storage_link_amount <= 0 || b->road_network_id != network) {
                continue;
            }
            resource = p->subtype;
            if (yard_stop(c, resource) != 0) {
                continue;
            }
            type = pharaoh_industry_material_type(resource);
            if (type < 0) {
                continue;
            }
            demand = yard_player(c)->workshop_space[type];
            if (demand <= 0) {
                continue;
            }
            if (b->subtype == type) {
                if (b->storage_link_amount < cap && b->storage_link_amount + 100 <= cap) {
                    return resource;
                }
            } else if (b->secondary_resource_model != 0 && b->secondary_resource_model == type) {
                if (b->secondary_input_stock < cap && b->secondary_input_stock + 100 <= cap) {
                    return resource;
                }
            }
        }
    }
    part = yard;
    for (int32_t i = 0;; ++i) {
        const PharaohBuildingTypeRecord *p;
        part = yard_bld(c, part)->next_storage_building_id;
        p = yard_bld(c, part);
        if (part >= 1 && p->storage_link_amount >= 1 && storage->resource_state[p->subtype] == 3) {
            return p->subtype;
        }
        if (i >= 7) {
            return -1;
        }
    }
}
