#include "pharaoh/walker/warehouseman_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/commerce/resource_ids.h"
#include "pharaoh/commerce/industry_delivery.h"
#include "pharaoh/core/percentage_scale.h"
#include "pharaoh/scenario/player_record.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,entertainment_building_id)==0x5e &&
    offsetof(PharaohWalkerQueryRecord,destination_payload_074)==0x74 &&
    offsetof(PharaohWalkerQueryRecord,carrier_stock_index)==0x7a && offsetof(PharaohWalkerQueryRecord,reserved_066)==0x66 &&
    offsetof(PharaohWalkerQueryRecord,cart_offset_x)==0x6c && offsetof(PharaohWalkerQueryRecord,cart_image_id)==0x180,
    "warehouseman layout");

enum { WalkerDead = 2, BuildingInUse = 1, Granary = 0x47, StorageYard = 0x48, StorageYardPart = 0x49,
    GranaryUpgraded = 0xbf, StorageYardSpace = 0xc1, Recruiter = 0x5f, Monument = 0xcc,
    RouteReached = 8, RouteFinished = 9, RouteLost = 10,
    WalkGroup = 82, CorpseGroup = 83 /* 0x00F55E44, 0x00F55E4C */ };

static PharaohBuildingTypeRecord *bld(const PharaohWarehousemanLive *c, int32_t id)
{
    return &c->buildings[id];
}

static const uint8_t *policies(const PharaohWarehousemanLive *c, const PharaohBuildingTypeRecord *b)
{
    return c->slots[b->storage_id].resource_state;
}

static int32_t player_stop(const PharaohWarehousemanLive *c, int32_t resource)
{
    return ((const PharaohScenarioPlayerRuntime *)(const void *)c->players
        + *c->current_player)->resource_stockpiled[resource];
}

static PharaohWalkerQueryRecord *current(const PharaohWarehousemanLive *c)
{
    return &c->walkers[*c->current_walker];
}

/* 0x0045E150: the food the getter granary wants most from the source granary,
   at most 800 and the getter's free space; removed from the source. */
int32_t pharaoh_granary_take_food_live(const PharaohWarehousemanLive *c, int32_t getter, int32_t source)
{
    const PharaohBuildingTypeRecord *a = bld(c, getter), *b = bld(c, source);
    const uint8_t *wanted = policies(c, a), *held = policies(c, b);
    int32_t best = 0, food = 0;

    for (int32_t r = 1; r <= 8; ++r) {
        if (wanted[r] != 2 || held[r] == 2) continue;
        if (b->granary_resource_stored[r] > best) {
            best = b->granary_resource_stored[r];
            food = r;
        }
    }
    if (best > 800) best = 800;
    if (best > a->granary_resource_stored[0]) best = a->granary_resource_stored[0];
    c->granary_remove(c->user_data, (int32_t)*c->current_player, source, food, best);
    *c->picked_food = (uint32_t)food;
    return best;
}

/* 0x0045DCC0: the fully staffed granary of `network` nearest to the walker
   that gets food `resource`, wants more of it and has over 100 free. */
int32_t pharaoh_granary_getting_destination_live(const PharaohWarehousemanLive *c, int32_t walker,
    int32_t resource, int32_t network)
{
    int32_t index, id;

    if (*c->editor_active != 0 || resource <= 0 || resource > 8 || player_stop(c, resource) != 0) return 0;
    *c->candidate_count = 0;
    for (id = 1; id <= *c->highest_building; ++id) {
        const PharaohBuildingTypeRecord *b = bld(c, id);
        const int16_t type = b->building_type;
        int16_t limit;
        if (b->state != BuildingInUse || (type != Granary && type != GranaryUpgraded) || b->has_road_access == 0 ||
                b->distance_from_entry <= 0 || (int32_t)b->road_network_id != network) continue;
        if (pharaoh_scale_value_to_percent(b->num_workers, c->model_workers[type * 10]).value < 100) continue;
        if (policies(c, b)[resource] != 2) continue;
        limit = c->slots[b->storage_id].get_amount[resource];
        if (limit <= b->granary_resource_stored[resource] || b->granary_resource_stored[0] <= 100) continue;
        c->candidate_buildings[*c->candidate_count] = id;
        ++*c->candidate_count;
        c->candidate_tiles[*c->candidate_count - 1] = *c->grid_origin + b->x +
            b->y * 228 + 229;
    }
    if (*c->candidate_count == 0) return 0;
    index = c->nearest(c->user_data, walker, c->candidate_tiles, *c->candidate_count);
    if (index == 0) return 0;
    id = c->candidate_buildings[index - 1];
    *c->result_x = bld(c, id)->x + 1;
    *c->result_y = bld(c, id)->y + 1;
    return id;
}

/* 0x0045DE80: the granary of the getter's network holding the most reachable
   food the getter gets; under 401 units the distance counts double. The
   native passes the getter's road x as both of its coordinates. */
int32_t pharaoh_granary_getting_source_live(const PharaohWarehousemanLive *c, int32_t getter)
{
    const PharaohBuildingTypeRecord *a = bld(c, getter);
    const uint8_t *wanted = policies(c, a);
    int32_t count = 0, best = 0, best_distance = 10000;

    for (int32_t r = 1; r <= 8; ++r)
        if (wanted[r] == 2) ++count;
    if (*c->editor_active != 0 || count <= 0) return 0;
    for (int32_t i = 0; i < *c->granary_count; ++i) {
        const int32_t id = c->granary_list[i];
        const PharaohBuildingTypeRecord *g = bld(c, id);
        const uint8_t *held;
        int32_t stock = 0, distance;
        if (g->road_network_id != a->road_network_id) continue;
        held = policies(c, g);
        for (int32_t r = 1; r <= 8; ++r)
            if (wanted[r] == 2 && held[r] != 2) stock += g->granary_resource_stored[r];
        if (stock <= 0) continue;
        distance = c->distance(c->user_data, g->road_access_x, g->road_access_y, a->road_access_x,
            a->road_access_x, a->distance_from_entry, g->distance_from_entry);
        if (stock <= 400) distance += distance;
        if (distance < best_distance) {
            best_distance = distance;
            best = id;
        }
    }
    *c->result_y = bld(c, best)->road_access_y;
    *c->result_x = bld(c, best)->road_access_x;
    return best;
}

/* 0x0045F450: the nearest building of `network` that accepts goods and
   requests the material kind of `resource` (its subtype). */
int32_t pharaoh_building_request_destination_live(const PharaohWarehousemanLive *c, int32_t walker,
    int32_t resource, int32_t network)
{
    static const int8_t kinds[33] = {
        21, 0, 0, 0, 0, 0, 22, 13, 8, 5, 7, 24, 9, 19, 1, 16, 10, 0, 4, 15, 11, 12, 3, 6, 0, 0,
        14, 17, 18, 23, 20, 25, 26 };
    int32_t kind, count = 0, index, id;

    if (player_stop(c, resource) != 0 || (uint32_t)(resource - 2) > 32u) return 0;
    kind = kinds[resource - 2];
    if (kind == 0) return 0;
    *c->candidate_count = 0;
    for (id = 1; id <= *c->highest_building; ++id) {
        const PharaohBuildingTypeRecord *b = bld(c, id);
        if (b->state != BuildingInUse || !pharaoh_industry_accepts_goods(b->building_type) || b->has_road_access == 0 ||
                b->distance_from_entry <= 0 || b->subtype != kind || (int32_t)b->road_network_id != network) continue;
        c->candidate_buildings[count] = id;
        ++count;
        c->candidate_tiles[count - 1] = *c->grid_origin + b->x + b->y * 228;
    }
    *c->candidate_count = count;
    if (count == 0) return 0;
    index = c->nearest(c->user_data, walker, c->candidate_tiles, count);
    if (index <= 0) return 0;
    id = c->candidate_buildings[index - 1];
    *c->result_x = bld(c, id)->road_access_x;
    *c->result_y = bld(c, id)->road_access_y;
    return id;
}

/* 0x0048CAA0: releases the destination's pending delivery, keeps the rest of
   the load and looks for the next destination. */
void pharaoh_walker_warehouseman_unload_live(const PharaohWarehousemanLive *c, int32_t amount,
    int32_t walker, int32_t network, int32_t finish)
{
    PharaohWalkerQueryRecord *w = &c->walkers[walker];
    PharaohBuildingTypeRecord *b = bld(c, w->entertainment_building_id);
    const int16_t type = b->building_type;
    int16_t load;

    if (pharaoh_industry_accepts_goods(type)) {
        const int32_t material = pharaoh_industry_material_resource(b->secondary_resource_model);
        if (type == Monument && (int32_t)w->resource_id == material) b->destination_payload_total = (int16_t)(b->destination_payload_total - 1);
        else b->destination_walker_count = (int16_t)(b->destination_walker_count - 1);
    } else if (type == Granary) {
        b->destination_walker_count = (int16_t)(b->destination_walker_count - 1);
        b->destination_payload_total = (int16_t)(b->destination_payload_total - (int16_t)w->destination_payload_074);
    }
    load = (int16_t)w->destination_payload_074;
    if (amount == load) {
        if ((uint8_t)finish != 0) {
            w->state = WalkerDead;
            w->wait_ticks = 0;
            return;
        }
        w->action_state = WarehousemanActionLeave;
        w->wait_ticks = 0;
        w->destination_x = w->source_x;
        w->destination_y = w->source_y;
        w->destination_payload_074 = 0;
        return;
    }
    w->destination_payload_074 = (uint16_t)(load - amount);
    if (c->choose_destination(c->user_data, walker, network) != 0) {
        w->action_state = WarehousemanActionDeliver;
        w->wait_ticks = 0;
        w->destination_x = (int16_t)*c->result_x;
        w->destination_y = (int16_t)*c->result_y;
    } else {
        w->action_state = WarehousemanActionIdle;
        w->reserved_066[0] = 2;
        w->wait_ticks = 0;
    }
}

static int heavy_cart(int32_t resource)
{
    return resource == ResourceBricks || resource == ResourcePlainStone || resource == ResourceLimestone || resource == ResourceGranite || resource == ResourceSandstone ||
        resource == ResourceMarble;
}

static int32_t pickup_amount(int32_t resource)
{
    return heavy_cart(resource) || resource == ResourceWeapons || resource == ResourceChariots ? 100 : 400;
}

static void route_end(const PharaohWarehousemanLive *c, PharaohWalkerQueryRecord *w)
{
    if (w->direction == RouteFinished) c->detach_slot(c->user_data, *c->current_walker);
    else if (w->direction == RouteLost) w->state = WalkerDead;
}

/* Moves the cart; returns the walker when its route reached the target. */
static PharaohWalkerQueryRecord *travel(const PharaohWarehousemanLive *c, int32_t speed)
{
    PharaohWalkerQueryRecord *w;

    c->cart_image(c->user_data, *c->current_walker);
    c->move(c->user_data, *c->current_walker, speed);
    w = current(c);
    if (w->direction == RouteReached) return w;
    route_end(c, w);
    return NULL;
}

static void head_to(const PharaohWarehousemanLive *c, int32_t building, uint8_t action)
{
    PharaohWalkerQueryRecord *w = current(c);

    w->entertainment_building_id = (int16_t)building;
    w->action_state = action;
    w->wait_ticks = 0;
    w->destination_x = (int16_t)*c->result_x;
    w->destination_y = (int16_t)*c->result_y;
}

static void head_home(const PharaohWarehousemanLive *c, PharaohWalkerQueryRecord *w)
{
    w->destination_x = w->source_x;
    w->destination_y = w->source_y;
    c->detach_slot(c->user_data, *c->current_walker);
}

/* The loading states 16 and 21 and the granary state 19 share the outcome. */
static void loaded(const PharaohWarehousemanLive *c, PharaohWalkerQueryRecord *w, uint8_t next)
{
    if (w->destination_payload_074 == 0) {
        w->resource_id = 0;
        w->action_state = WarehousemanActionIdle;
        c->detach_slot(c->user_data, *c->current_walker);
        return;
    }
    w->resource_id = w->carrier_stock_index;
    w->action_state = next;
    w->wait_ticks = 0;
    head_home(c, w);
}

static void withdraw(const PharaohWarehousemanLive *c, PharaohWalkerQueryRecord *w, uint8_t next)
{
    const int32_t resource = w->carrier_stock_index, amount = pickup_amount(resource);
    const int32_t taken = c->storage_withdraw(c->user_data, (int32_t)*c->current_player,
        w->entertainment_building_id, resource, amount);

    w = current(c);
    w->destination_payload_074 = (uint16_t)(taken == amount ? 0 : taken == 0 ? amount : amount - taken);
    loaded(c, w, next);
}

/* State 8 of a granary walker: fetch food it gets or deliver its load. */
static void granary_idle(const PharaohWarehousemanLive *c, int32_t home, int32_t network)
{
    PharaohWalkerQueryRecord *w = current(c);
    int32_t found;

    if (w->resource_id == ResourceNone) {
        found = c->getting_source(c->user_data, home);
        if (found != 0) {
            head_to(c, found, WarehousemanActionToGranarySource);
            return;
        }
        found = c->find_source(c->user_data, home, current(c)->carrier_stock_index, 0);
        if (found != 0) {
            head_to(c, found, bld(c, found)->building_type == StorageYard ? WarehousemanActionToYardForGranary : WarehousemanActionToGranarySource);
            return;
        }
        current(c)->action_state = WarehousemanActionIdle;
        c->cart_image(c->user_data, *c->current_walker);
        return;
    }
    found = (int32_t)c->food_destination(c->user_data, 0, (uint32_t)*c->current_walker, w->resource_id,
        (uint32_t)network);
    if (found == 0) found = (int32_t)c->storage_destination(c->user_data, 0, (uint32_t)*c->current_walker,
        current(c)->resource_id, (uint32_t)network);
    if (found == 0) found = (int32_t)c->food_destination(c->user_data, 1, (uint32_t)*c->current_walker,
        current(c)->resource_id, (uint32_t)network);
    if (found != 0) {
        head_to(c, found, WarehousemanActionDeliver);
        return;
    }
    c->cart_image(c->user_data, *c->current_walker);
    w = current(c);
    found = policies(c, bld(c, home))[w->resource_id];
    if (found == 3 || found == 2) {
        w->action_state = WarehousemanActionIdle;
        return;
    }
    w->entertainment_building_id = (int16_t)home;
    w->action_state = WarehousemanActionDeliver;
    w->wait_ticks = 0;
    w->destination_x = bld(c, home)->x;
    w->destination_y = bld(c, home)->y;
}

/* State 8 of a yard walker; returns 0 when the walker was removed. */
static int yard_idle(const PharaohWarehousemanLive *c, int32_t home, int32_t network)
{
    PharaohWalkerQueryRecord *w = current(c);
    int32_t found, first = 0, second = 0, first_percent = 100, second_percent = 100;
    int32_t first_source = 0, second_source = 0, resource;

    if (w->resource_id == ResourceNone) {
        c->gathering_rank(c->user_data, home, &second, &first, &second_percent, &first_percent,
            &first_source, &second_source);
        resource = bld(c, home)->storage_walker_id_b6 == *c->current_walker && first != 0 ? first : second;
        found = c->find_source(c->user_data, home, resource, 0);
        if (found == 0) {
            current(c)->state = WalkerDead;
            return 0;
        }
        w = current(c);
        w->carrier_stock_index = (uint8_t)resource;
        w->destination_payload_074 = 0;
        w->entertainment_building_id = (int16_t)found;
        w->action_state = bld(c, found)->building_type == StorageYard ? WarehousemanActionToYardSource : WarehousemanActionToGranarySource;
        w->wait_ticks = 0;
        w->destination_x = (int16_t)*c->result_x;
        w->destination_y = (int16_t)*c->result_y;
        w->terrain_usage = 3;
        return 1;
    }
    found = (int32_t)c->monument_destination(c->user_data, w->x, w->y, w->resource_id, (uint32_t)network);
    if (found == 0) found = (int32_t)c->industry_destination(c->user_data, (uint32_t)*c->current_walker,
        current(c)->resource_id, (uint32_t)network);
    if (found == 0) found = (int32_t)c->food_destination(c->user_data, 0, (uint32_t)*c->current_walker,
        current(c)->resource_id, (uint32_t)network);
    if (found == 0) found = c->getting_destination(c->user_data, *c->current_walker,
        current(c)->resource_id, network);
    if (found == 0) found = (int32_t)c->storage_destination(c->user_data, (uint32_t)home,
        (uint32_t)*c->current_walker, current(c)->resource_id, (uint32_t)network);
    if (found == 0) found = c->request_destination(c->user_data, *c->current_walker,
        current(c)->resource_id, network);
    if (found != 0) {
        head_to(c, found, WarehousemanActionDeliver);
        return 1;
    }
    c->cart_image(c->user_data, *c->current_walker);
    current(c)->action_state = WarehousemanActionIdle;
    return 1;
}

static int idle(const PharaohWarehousemanLive *c, int32_t id, int32_t network)
{
    PharaohWalkerQueryRecord *w = current(c);
    const int32_t home = w->building_id;
    const PharaohBuildingTypeRecord *b = bld(c, home);
    int16_t type;

    if (b->state != BuildingInUse || (b->walker_id != id && b->walker_id2 != id && b->storage_walker_id_b6 != id))
        w->state = WalkerDead;
    if (++w->wait_ticks > 2) {
        type = b->building_type;
        if (type == Granary || type == GranaryUpgraded) granary_idle(c, home, network);
        else if (!yard_idle(c, home, network)) return 0;
    }
    current(c)->animation_frame = 0;
    c->cart_image(c->user_data, *c->current_walker);
    return 1;
}

static void unload_at(const PharaohWarehousemanLive *c, int32_t network)
{
    PharaohWalkerQueryRecord *w = current(c);
    const int32_t target = w->entertainment_building_id;
    int32_t amount;

    c->follow_link(c->user_data, target);
    c->cart_image(c->user_data, *c->current_walker);
    w = current(c);
    if (++w->wait_ticks > 4) {
        c->cart_image(c->user_data, *c->current_walker);
        w = current(c);
        switch (bld(c, target)->building_type) {
        case Granary: case GranaryUpgraded:
            amount = c->granary_add(c->user_data, target, w->resource_id, 0, (int16_t)w->destination_payload_074);
            break;
        case StorageYard: case StorageYardPart: case StorageYardSpace:
            amount = c->storage_deliver(c->user_data, (int32_t)*c->current_player, target, w->resource_id,
                (int16_t)w->destination_payload_074);
            break;
        case Recruiter:
            amount = c->recruiter_add(c->user_data, target, (int16_t)w->destination_payload_074, w->resource_id);
            break;
        default:
            amount = c->workshop_add(c->user_data, target, (int16_t)w->destination_payload_074, w->resource_id);
            break;
        }
        c->unload(c->user_data, amount, *c->current_walker, network, 0);
    }
    current(c)->animation_frame = 0;
}

static void image(const PharaohWarehousemanLive *c)
{
    PharaohWalkerQueryRecord *w = current(c);
    int32_t dir = (int8_t)w->direction < 8 ? (int8_t)w->direction : (int8_t)w->previous_direction;

    dir -= *c->orientation;
    *c->image_direction = dir;
    if (dir < 0) *c->image_direction = dir += 8;
    if (w->action_state == WalkerActionDying) {
        w->image_id = c->image_groups[CorpseGroup][0] + c->corpse_offsets[w->wait_ticks / 2];
        w->cart_image_id = 0;
    } else if (w->action_state != WalkerActionOnFerry) {
        w->image_id = c->image_groups[WalkGroup][0] + w->animation_frame * 8 + dir;
    }
    if (w->cart_image_id != 0) {
        int32_t index = dir;
        w->cart_image_id += dir;
        if (heavy_cart(w->resource_id) || (w->resource_id == ResourceNone && heavy_cart(w->carrier_stock_index))) {
            index += 4;
            if (index >= 8) index -= 8;
        }
        w->cart_offset_x = c->cart_offsets[index][0];
        w->cart_offset_y = c->cart_offsets[index][1];
    }
}

void pharaoh_walker_warehouseman_action_live(const PharaohWarehousemanLive *c)
{
    const int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    const int32_t speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    int32_t network, home, amount;

    w->terrain_usage = 1;
    if (++w->animation_frame >= 12) w->animation_frame = 0;
    w->cart_image_id = 0;
    network = c->road_networks[w->grid_offset];
    switch (w->action_state) {
    case WalkerActionFighting:
        c->melee(c->user_data, id);
        break;
    case WalkerActionDying:
        c->corpse_tick(c->user_data, id);
        break;
    case WarehousemanActionIdle:
        if (!idle(c, id, network)) return;
        break;
    case WarehousemanActionDeliver:
        if ((w = travel(c, speed)) != NULL) w->action_state = WarehousemanActionUnloading;
        break;
    case WarehousemanActionUnloading:
        unload_at(c, network);
        break;
    case WarehousemanActionLeave:
        c->cart_image(c->user_data, id);
        c->move(c->user_data, *c->current_walker, speed);
        w = current(c);
        if (w->direction == RouteReached) w->state = WalkerDead;
        else route_end(c, w);
        break;
    case WarehousemanActionToGetterSource:
        if ((w = travel(c, speed)) != NULL) w->action_state = WarehousemanActionTakeFood;
        break;
    case WarehousemanActionTakeFood:
        home = w->building_id;
        if (++w->wait_ticks > 4) {
            amount = c->take_food(c->user_data, home, w->entertainment_building_id);
            w = current(c);
            w->destination_payload_074 = (uint16_t)amount;
            w->resource_id = (uint8_t)*c->picked_food;
            w->action_state = WarehousemanActionReturnFood;
            w->wait_ticks = 0;
            head_home(c, w);
        }
        current(c)->animation_frame = 0;
        break;
    case WarehousemanActionToGranarySource:
        if ((w = travel(c, speed)) != NULL) w->action_state = WarehousemanActionLoadAtGranary;
        break;
    case WarehousemanActionLoadAtGranary:
        c->cart_image(c->user_data, id);
        w = current(c);
        home = w->building_id;
        if (++w->wait_ticks > 4) {
            amount = c->granary_remove(c->user_data, (int32_t)*c->current_player, w->entertainment_building_id,
                w->carrier_stock_index, 400);
            w = current(c);
            w->destination_payload_074 = (uint16_t)(amount == 400 ? 0 : amount == 0 ? 400 : amount);
            loaded(c, w, bld(c, home)->building_type == Granary ? WarehousemanActionReturnFood : WarehousemanActionReturnGoods);
        }
        current(c)->animation_frame = 0;
        break;
    case WarehousemanActionToYardForGranary:
        if ((w = travel(c, speed)) != NULL) w->action_state = WarehousemanActionLoadAtYardForGranary;
        break;
    case WarehousemanActionLoadAtYardForGranary:
        if (++w->wait_ticks > 4) withdraw(c, w, WarehousemanActionReturnFood);
        current(c)->animation_frame = 0;
        break;
    case WarehousemanActionReturnFood:
        home = w->building_id;
        if ((w = travel(c, speed)) != NULL) {
            amount = c->granary_add(c->user_data, home, w->resource_id, 0, (int16_t)w->destination_payload_074);
            c->unload(c->user_data, amount, *c->current_walker, network, 1);
        }
        break;
    case WarehousemanActionToYardSource:
        w->terrain_usage = 3;
        if ((w = travel(c, speed)) != NULL) w->action_state = WarehousemanActionLoadAtYard;
        break;
    case WarehousemanActionLoadAtYard:
        w->terrain_usage = 3;
        if (++w->wait_ticks > 4) {
            w->destination_payload_074 = 0;
            withdraw(c, w, WarehousemanActionReturnGoods);
        }
        current(c)->animation_frame = 0;
        break;
    case WarehousemanActionReturnGoods:
        w->terrain_usage = 3;
        home = w->building_id;
        if ((w = travel(c, speed)) != NULL) {
            amount = c->storage_deliver(c->user_data, (int32_t)*c->current_player, home, w->resource_id,
                (int16_t)w->destination_payload_074);
            c->unload(c->user_data, amount, *c->current_walker, network, 1);
        }
        break;
    case WalkerActionWaitingForFerry:
        w->animation_frame = 0;
        c->cart_image(c->user_data, id);
        w = current(c);
        w->image_id = c->image_groups[WalkGroup][0] + *c->image_direction + 1;
        if (++w->wait_ticks > 100) {
            w->wait_ticks = 0;
            if (c->queued_for_ferry(c->user_data, *c->current_walker) == 0) current(c)->action_state = WarehousemanActionIdle;
        }
        break;
    case WalkerActionOnFerry:
        w->image_id = 0;
        if (w->cart_image_id != 0) w->cart_image_id = 0;
        break;
    default:
        w->action_state = WarehousemanActionIdle;
        break;
    }
    image(c);
}
