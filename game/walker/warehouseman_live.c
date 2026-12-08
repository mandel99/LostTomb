#include "pharaoh/walker/warehouseman_live.h"
#include "pharaoh/commerce/industry_delivery.h"
#include "pharaoh/core/percentage_scale.h"
#include <stddef.h>
#include <string.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,entertainment_building_id)==0x5e &&
    offsetof(PharaohWalkerQueryRecord,destination_payload_074)==0x74 &&
    offsetof(PharaohWalkerQueryRecord,carrier_stock_index)==0x7a && offsetof(PharaohWalkerQueryRecord,reserved_066)==0x66 &&
    offsetof(PharaohWalkerQueryRecord,cart_offset_x)==0x6c && offsetof(PharaohWalkerQueryRecord,cart_image_id)==0x180,
    "warehouseman layout");

enum { WalkerDead = 2, BuildingInUse = 1, Granary = 0x47, StorageYard = 0x48, StorageYardPart = 0x49,
    GranaryUpgraded = 0xbf, StorageYardSpace = 0xc1, Recruiter = 0x5f, Monument = 0xcc,
    Hidden = 6, Ferry = 7, Corpse = 4, Melee = 5, Idle = 8, Deliver = 9, Unloading = 10, Leave = 11,
    ToGetterSource = 12, TakeFood = 13, ReturnFood = 14, ToYardSource = 15, LoadAtYard = 16,
    ReturnGoods = 17, ToGranarySource = 18, LoadAtGranary = 19, ToYardForGranary = 20,
    LoadAtYardForGranary = 21, RouteReached = 8, RouteFinished = 9, RouteLost = 10,
    WalkGroup = 82, CorpseGroup = 83 /* 0x00F55E44, 0x00F55E4C */ };

static uint8_t *bld(const PharaohWarehousemanLive *c, int32_t id)
{
    return (uint8_t *)(void *)&c->buildings[id];
}

static int16_t get16(const uint8_t *p, size_t offset)
{
    int16_t v;
    memcpy(&v, p + offset, sizeof v);
    return v;
}

static void set16(uint8_t *p, size_t offset, int16_t v)
{
    memcpy(p + offset, &v, sizeof v);
}

static const uint8_t *policies(const PharaohWarehousemanLive *c, const uint8_t *b)
{
    return c->slots[b[0xc1]].resource_state;
}

static int32_t player_stop(const PharaohWarehousemanLive *c, int32_t resource)
{
    int32_t stop;
    memcpy(&stop, c->players + (size_t)*c->current_player * 0x49d8u + 0x2a88 + (size_t)resource * 4u,
        sizeof stop);
    return stop;
}

static PharaohWalkerQueryRecord *current(const PharaohWarehousemanLive *c)
{
    return &c->walkers[*c->current_walker];
}

/* 0x0045E150: the food the getter granary wants most from the source granary,
   at most 800 and the getter's free space; removed from the source. */
int32_t pharaoh_granary_take_food_live(const PharaohWarehousemanLive *c, int32_t getter, int32_t source)
{
    const uint8_t *a = bld(c, getter), *b = bld(c, source);
    const uint8_t *wanted = policies(c, a), *held = policies(c, b);
    int32_t best = 0, food = 0;

    for (int32_t r = 1; r <= 8; ++r) {
        if (wanted[r] != 2 || held[r] == 2) continue;
        if (get16(b, 0x56 + (size_t)r * 2u) > best) {
            best = get16(b, 0x56 + (size_t)r * 2u);
            food = r;
        }
    }
    if (best > 800) best = 800;
    if (best > get16(a, 0x56)) best = get16(a, 0x56);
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
        const uint8_t *b = bld(c, id);
        const int16_t type = get16(b, 0x10);
        int16_t limit;
        if (b[0] != BuildingInUse || (type != Granary && type != GranaryUpgraded) || b[0x44] == 0 ||
                get16(b, 0x20) <= 0 || (int32_t)b[0x14] != network) continue;
        if (pharaoh_scale_value_to_percent(get16(b, 0x40), c->model_workers[type * 10]).value < 100) continue;
        if (policies(c, b)[resource] != 2) continue;
        memcpy(&limit, (const uint8_t *)&c->slots[b[0xc1]] + 0x78 + (size_t)resource * 2u, sizeof limit);
        if (limit <= get16(b, 0x56 + (size_t)resource * 2u) || get16(b, 0x56) <= 100) continue;
        c->candidate_buildings[*c->candidate_count] = id;
        ++*c->candidate_count;
        c->candidate_tiles[*c->candidate_count - 1] = *c->grid_origin + get16(b, 0x06) +
            get16(b, 0x08) * 228 + 229;
    }
    if (*c->candidate_count == 0) return 0;
    index = c->nearest(c->user_data, walker, c->candidate_tiles, *c->candidate_count);
    if (index == 0) return 0;
    id = c->candidate_buildings[index - 1];
    *c->result_x = get16(bld(c, id), 0x06) + 1;
    *c->result_y = get16(bld(c, id), 0x08) + 1;
    return id;
}

/* 0x0045DE80: the granary of the getter's network holding the most reachable
   food the getter gets; under 401 units the distance counts double. The
   native passes the getter's road x as both of its coordinates. */
int32_t pharaoh_granary_getting_source_live(const PharaohWarehousemanLive *c, int32_t getter)
{
    const uint8_t *a = bld(c, getter), *wanted = policies(c, a);
    int32_t count = 0, best = 0, best_distance = 10000;

    for (int32_t r = 1; r <= 8; ++r)
        if (wanted[r] == 2) ++count;
    if (*c->editor_active != 0 || count <= 0) return 0;
    for (int32_t i = 0; i < *c->granary_count; ++i) {
        const int32_t id = c->granary_list[i];
        const uint8_t *g = bld(c, id), *held;
        int32_t stock = 0, distance;
        if (g[0x14] != a[0x14]) continue;
        held = policies(c, g);
        for (int32_t r = 1; r <= 8; ++r)
            if (wanted[r] == 2 && held[r] != 2) stock += get16(g, 0x56 + (size_t)r * 2u);
        if (stock <= 0) continue;
        distance = c->distance(c->user_data, get16(g, 0x26), get16(g, 0x28), get16(a, 0x26),
            get16(a, 0x26), get16(a, 0x20), get16(g, 0x20));
        if (stock <= 400) distance += distance;
        if (distance < best_distance) {
            best_distance = distance;
            best = id;
        }
    }
    *c->result_y = get16(bld(c, best), 0x28);
    *c->result_x = get16(bld(c, best), 0x26);
    return best;
}

/* 0x0045F450: the nearest building of `network` that accepts goods and
   requests the material kind of `resource` (WORD +0x12). */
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
        const uint8_t *b = bld(c, id);
        if (b[0] != BuildingInUse || !pharaoh_industry_accepts_goods(get16(b, 0x10)) || b[0x44] == 0 ||
                get16(b, 0x20) <= 0 || get16(b, 0x12) != kind || (int32_t)b[0x14] != network) continue;
        c->candidate_buildings[count] = id;
        ++count;
        c->candidate_tiles[count - 1] = *c->grid_origin + get16(b, 0x06) + get16(b, 0x08) * 228;
    }
    *c->candidate_count = count;
    if (count == 0) return 0;
    index = c->nearest(c->user_data, walker, c->candidate_tiles, count);
    if (index <= 0) return 0;
    id = c->candidate_buildings[index - 1];
    *c->result_x = get16(bld(c, id), 0x26);
    *c->result_y = get16(bld(c, id), 0x28);
    return id;
}

/* 0x0048CAA0: releases the destination's pending delivery, keeps the rest of
   the load and looks for the next destination. */
void pharaoh_walker_warehouseman_unload_live(const PharaohWarehousemanLive *c, int32_t amount,
    int32_t walker, int32_t network, int32_t finish)
{
    PharaohWalkerQueryRecord *w = &c->walkers[walker];
    uint8_t *b = bld(c, w->entertainment_building_id);
    const int16_t type = get16(b, 0x10);
    int16_t load;

    if (pharaoh_industry_accepts_goods(type)) {
        const int32_t material = pharaoh_industry_material_resource(get16(b, 0xce));
        if (type == Monument && (int32_t)w->resource_id == material) set16(b, 0x106, (int16_t)(get16(b, 0x106) - 1));
        else set16(b, 0x104, (int16_t)(get16(b, 0x104) - 1));
    } else if (type == Granary) {
        set16(b, 0x104, (int16_t)(get16(b, 0x104) - 1));
        set16(b, 0x106, (int16_t)(get16(b, 0x106) - (int16_t)w->destination_payload_074));
    }
    load = (int16_t)w->destination_payload_074;
    if (amount == load) {
        if ((uint8_t)finish != 0) {
            w->state = WalkerDead;
            w->wait_ticks = 0;
            return;
        }
        w->action_state = Leave;
        w->wait_ticks = 0;
        w->destination_x = w->source_x;
        w->destination_y = w->source_y;
        w->destination_payload_074 = 0;
        return;
    }
    w->destination_payload_074 = (uint16_t)(load - amount);
    if (c->choose_destination(c->user_data, walker, network) != 0) {
        w->action_state = Deliver;
        w->wait_ticks = 0;
        w->destination_x = (int16_t)*c->result_x;
        w->destination_y = (int16_t)*c->result_y;
    } else {
        w->action_state = Idle;
        w->reserved_066[0] = 2;
        w->wait_ticks = 0;
    }
}

static int heavy_cart(int32_t resource)
{
    return resource == 12 || resource == 24 || resource == 25 || resource == 26 || resource == 30 ||
        resource == 35;
}

static int32_t pickup_amount(int32_t resource)
{
    return heavy_cart(resource) || resource == 10 || resource == 28 ? 100 : 400;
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
        w->action_state = Idle;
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

    if (w->resource_id == 0) {
        found = c->getting_source(c->user_data, home);
        if (found != 0) {
            head_to(c, found, ToGranarySource);
            return;
        }
        found = c->find_source(c->user_data, home, current(c)->carrier_stock_index, 0);
        if (found != 0) {
            head_to(c, found, get16(bld(c, found), 0x10) == StorageYard ? ToYardForGranary : ToGranarySource);
            return;
        }
        current(c)->action_state = Idle;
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
        head_to(c, found, Deliver);
        return;
    }
    c->cart_image(c->user_data, *c->current_walker);
    w = current(c);
    found = policies(c, bld(c, home))[w->resource_id];
    if (found == 3 || found == 2) {
        w->action_state = Idle;
        return;
    }
    w->entertainment_building_id = (int16_t)home;
    w->action_state = Deliver;
    w->wait_ticks = 0;
    w->destination_x = get16(bld(c, home), 0x06);
    w->destination_y = get16(bld(c, home), 0x08);
}

/* State 8 of a yard walker; returns 0 when the walker was removed. */
static int yard_idle(const PharaohWarehousemanLive *c, int32_t home, int32_t network)
{
    PharaohWalkerQueryRecord *w = current(c);
    int32_t found, first = 0, second = 0, first_percent = 100, second_percent = 100;
    int32_t first_source = 0, second_source = 0, resource;

    if (w->resource_id == 0) {
        c->gathering_rank(c->user_data, home, &second, &first, &second_percent, &first_percent,
            &first_source, &second_source);
        resource = get16(bld(c, home), 0xb6) == *c->current_walker && first != 0 ? first : second;
        found = c->find_source(c->user_data, home, resource, 0);
        if (found == 0) {
            current(c)->state = WalkerDead;
            return 0;
        }
        w = current(c);
        w->carrier_stock_index = (uint8_t)resource;
        w->destination_payload_074 = 0;
        w->entertainment_building_id = (int16_t)found;
        w->action_state = get16(bld(c, found), 0x10) == StorageYard ? ToYardSource : ToGranarySource;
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
        head_to(c, found, Deliver);
        return 1;
    }
    c->cart_image(c->user_data, *c->current_walker);
    current(c)->action_state = Idle;
    return 1;
}

static int idle(const PharaohWarehousemanLive *c, int32_t id, int32_t network)
{
    PharaohWalkerQueryRecord *w = current(c);
    const int32_t home = w->building_id;
    const uint8_t *b = bld(c, home);
    int16_t type;

    if (b[0] != BuildingInUse || (get16(b, 0x2a) != id && get16(b, 0x2c) != id && get16(b, 0xb6) != id))
        w->state = WalkerDead;
    if (++w->wait_ticks > 2) {
        type = get16(b, 0x10);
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
        switch (get16(bld(c, target), 0x10)) {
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
    if (w->action_state == Corpse) {
        w->image_id = c->image_groups[CorpseGroup][0] + c->corpse_offsets[w->wait_ticks / 2];
        w->cart_image_id = 0;
    } else if (w->action_state != Hidden) {
        w->image_id = c->image_groups[WalkGroup][0] + w->animation_frame * 8 + dir;
    }
    if (w->cart_image_id != 0) {
        int32_t index = dir;
        w->cart_image_id += dir;
        if (heavy_cart(w->resource_id) || (w->resource_id == 0 && heavy_cart(w->carrier_stock_index))) {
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
    const int32_t speed = c->walker_type_stats[w->type * 14 + 7];
    int32_t network, home, amount;

    w->terrain_usage = 1;
    if (++w->animation_frame >= 12) w->animation_frame = 0;
    w->cart_image_id = 0;
    network = c->road_networks[w->grid_offset];
    switch (w->action_state) {
    case Melee:
        c->melee(c->user_data, id);
        break;
    case Corpse:
        c->corpse_tick(c->user_data, id);
        break;
    case Idle:
        if (!idle(c, id, network)) return;
        break;
    case Deliver:
        if ((w = travel(c, speed)) != NULL) w->action_state = Unloading;
        break;
    case Unloading:
        unload_at(c, network);
        break;
    case Leave:
        c->cart_image(c->user_data, id);
        c->move(c->user_data, *c->current_walker, speed);
        w = current(c);
        if (w->direction == RouteReached) w->state = WalkerDead;
        else route_end(c, w);
        break;
    case ToGetterSource:
        if ((w = travel(c, speed)) != NULL) w->action_state = TakeFood;
        break;
    case TakeFood:
        home = w->building_id;
        if (++w->wait_ticks > 4) {
            amount = c->take_food(c->user_data, home, w->entertainment_building_id);
            w = current(c);
            w->destination_payload_074 = (uint16_t)amount;
            w->resource_id = (uint8_t)*c->picked_food;
            w->action_state = ReturnFood;
            w->wait_ticks = 0;
            head_home(c, w);
        }
        current(c)->animation_frame = 0;
        break;
    case ToGranarySource:
        if ((w = travel(c, speed)) != NULL) w->action_state = LoadAtGranary;
        break;
    case LoadAtGranary:
        c->cart_image(c->user_data, id);
        w = current(c);
        home = w->building_id;
        if (++w->wait_ticks > 4) {
            amount = c->granary_remove(c->user_data, (int32_t)*c->current_player, w->entertainment_building_id,
                w->carrier_stock_index, 400);
            w = current(c);
            w->destination_payload_074 = (uint16_t)(amount == 400 ? 0 : amount == 0 ? 400 : amount);
            loaded(c, w, get16(bld(c, home), 0x10) == Granary ? ReturnFood : ReturnGoods);
        }
        current(c)->animation_frame = 0;
        break;
    case ToYardForGranary:
        if ((w = travel(c, speed)) != NULL) w->action_state = LoadAtYardForGranary;
        break;
    case LoadAtYardForGranary:
        if (++w->wait_ticks > 4) withdraw(c, w, ReturnFood);
        current(c)->animation_frame = 0;
        break;
    case ReturnFood:
        home = w->building_id;
        if ((w = travel(c, speed)) != NULL) {
            amount = c->granary_add(c->user_data, home, w->resource_id, 0, (int16_t)w->destination_payload_074);
            c->unload(c->user_data, amount, *c->current_walker, network, 1);
        }
        break;
    case ToYardSource:
        w->terrain_usage = 3;
        if ((w = travel(c, speed)) != NULL) w->action_state = LoadAtYard;
        break;
    case LoadAtYard:
        w->terrain_usage = 3;
        if (++w->wait_ticks > 4) {
            w->destination_payload_074 = 0;
            withdraw(c, w, ReturnGoods);
        }
        current(c)->animation_frame = 0;
        break;
    case ReturnGoods:
        w->terrain_usage = 3;
        home = w->building_id;
        if ((w = travel(c, speed)) != NULL) {
            amount = c->storage_deliver(c->user_data, (int32_t)*c->current_player, home, w->resource_id,
                (int16_t)w->destination_payload_074);
            c->unload(c->user_data, amount, *c->current_walker, network, 1);
        }
        break;
    case Ferry:
        w->animation_frame = 0;
        c->cart_image(c->user_data, id);
        w = current(c);
        w->image_id = c->image_groups[WalkGroup][0] + *c->image_direction + 1;
        if (++w->wait_ticks > 100) {
            w->wait_ticks = 0;
            if (c->queued_for_ferry(c->user_data, *c->current_walker) == 0) current(c)->action_state = Idle;
        }
        break;
    case Hidden:
        w->image_id = 0;
        if (w->cart_image_id != 0) w->cart_image_id = 0;
        break;
    default:
        w->action_state = Idle;
        break;
    }
    image(c);
}
