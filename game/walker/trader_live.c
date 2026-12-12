#include "pharaoh/walker/trader_live.h"
#include "pharaoh/commerce/resource_ids.h"
#include "pharaoh/walker/walker_action_ids.h"
#include <stddef.h>
#include "pharaoh/scenario/player_record.h"
_Static_assert(offsetof(PharaohWalkerQueryRecord,entertainment_building_id)==0x5e &&
    offsetof(PharaohWalkerQueryRecord,is_ghost)==0x65 && offsetof(PharaohWalkerQueryRecord,reserved_06e)==0x6e &&
    offsetof(PharaohWalkerQueryRecord,terrain_usage)==0x72 &&
    offsetof(PharaohWalkerQueryRecord,destination_payload_074)==0x74 &&
    offsetof(PharaohWalkerQueryRecord,transport_state_154)==0x154 &&
    offsetof(PharaohWalkerQueryRecord,cart_image_id)==0x180 &&
    offsetof(PharaohBuildingTypeRecord,road_access_x)==0x26 &&
    offsetof(PharaohBuildingTypeRecord,num_workers)==0x40, "trader layout");

enum { WalkerDead = 2, BuildingInUse = 1,
    RouteReached = 8, RouteFinished = 9, RouteLost = 10,
    TraderStride = 106, TraderRoute = 4,
    /* caravan, type 19 */
    CaravanGroup = 597, CaravanCorpseGroup = 598, /* 0x00F56E5C, 0x00F56E64 */
    /* native trader, type 58 */
    NativeGroup = 82, NativeCorpseGroup = 83, NativeCartGroup = 53 /* 0x00F55E44, 0x00F55E4C, 0x00F55D5C */ };

static PharaohWalkerQueryRecord *current(const PharaohTraderWalkerLive *c)
{
    return &c->walkers[*c->current_walker];
}

static int32_t walk_speed(const PharaohTraderWalkerLive *c, const PharaohWalkerQueryRecord *w)
{
    return pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
}

static void leave_city(const PharaohTraderWalkerLive *c, PharaohWalkerQueryRecord *w)
{
    const PharaohScenarioPlayerRuntime *player = (const PharaohScenarioPlayerRuntime *)(const void *)c->players + *c->current_player;
    w->destination_x = player->kingdom_exit_x;
    w->destination_y = player->kingdom_exit_y;
}

static void count_traded(const PharaohTraderWalkerLive *c, int32_t trader, int32_t resource)
{
    ++c->route_traded[resource + c->traders[trader * TraderStride + TraderRoute] * 36];
}

static void go_to_found_yard(const PharaohTraderWalkerLive *c, PharaohWalkerQueryRecord *w,
    int32_t yard, uint8_t state)
{
    w->entertainment_building_id = (int16_t)yard;
    w->action_state = state;
    w->wait_ticks = 0;
    w->destination_x = (int16_t)*c->result_x;
    w->destination_y = (int16_t)*c->result_y;
}

static int32_t image_direction(const PharaohTraderWalkerLive *c, const PharaohWalkerQueryRecord *w)
{
    int32_t dir = (int8_t)w->direction < 8 ? (int8_t)w->direction : (int8_t)w->previous_direction;

    dir -= *c->orientation;
    *c->image_direction = dir;
    if (dir < 0) *c->image_direction = dir += 8;
    return dir;
}

static void caravan_wait(const PharaohTraderWalkerLive *c, int32_t id)
{
    PharaohWalkerQueryRecord *w = current(c);

    if (++w->wait_ticks > 20) {
        const int32_t yard = c->yard_search(c->user_data, id, w->x, w->y, w->reserved_06e[0], 0);
        w = current(c);
        if (yard != 0) {
            w->entertainment_building_id = (int16_t)yard;
            w->action_state = TradeCaravanActionToYard;
            w->wait_ticks = 0;
            w->destination_x = c->buildings[yard].road_access_x;
            w->destination_y = c->buildings[yard].road_access_y;
        } else {
            w->action_state = TradeCaravanActionLeaving;
            w->wait_ticks = 0;
            leave_city(c, w);
        }
    } else {
        w->is_ghost = 1;
    }
    w->animation_frame = 0;
}

static void caravan_to_yard(const PharaohTraderWalkerLive *c, int32_t id, int32_t speed)
{
    PharaohWalkerQueryRecord *w;
    const PharaohBuildingTypeRecord *yard;

    c->move(c->user_data, id, speed);
    w = current(c);
    if (w->direction == RouteReached) {
        w->action_state = TradeCaravanActionTrading;
    } else if (w->direction == RouteFinished) {
        c->detach_slot(c->user_data, id);
    } else if (w->direction == RouteLost) {
        if (++w->transport_state_154 >= 100) {
            w->state = WalkerDead;
            w->is_ghost = 1;
        }
    } else {
        w->transport_state_154 = 0;
    }
    w = current(c);
    yard = &c->buildings[w->entertainment_building_id];
    if (yard->state != BuildingInUse || yard->num_workers == 0) {
        c->detach_slot(c->user_data, id);
        w = current(c);
        w->action_state = TradeCaravanActionWaiting;
        w->wait_ticks = 20;
    }
}

static void caravan_trade(const PharaohTraderWalkerLive *c, int32_t id)
{
    PharaohWalkerQueryRecord *w = current(c);

    if (++w->wait_ticks > 10) {
        int32_t failed = 0, resource = 0;
        w->wait_ticks = 0;
        if (c->storage_can_export(c->user_data, id, w->owner, w->entertainment_building_id,
                w->reserved_06e[0]) != 0) {
            w = current(c);
            resource = c->trade_export(c->user_data, w->owner, w->entertainment_building_id,
                w->reserved_06e[0]);
        }
        if (resource != ResourceNone) {
            count_traded(c, current(c)->reserved_06e[0], resource);
            c->record_bought(c->user_data, id, resource);
            ++current(c)->reserved_06e[1];
        } else {
            failed = 1;
        }
        w = current(c);
        resource = 0;
        if (c->storage_can_import(c->user_data, id, w->owner, w->entertainment_building_id,
                w->reserved_06e[0]) != 0) {
            w = current(c);
            resource = c->trade_import(c->user_data, w->owner, w->entertainment_building_id,
                w->reserved_06e[0]);
        }
        if (resource != ResourceNone) {
            count_traded(c, current(c)->reserved_06e[0], resource);
            c->record_sold(c->user_data, id, resource);
            ++current(c)->destination_payload_074;
        } else {
            ++failed;
        }
        if (failed == 2) {
            int32_t yard;
            w = current(c);
            yard = c->yard_search(c->user_data, id, w->x, w->y, w->reserved_06e[0], -1);
            w = current(c);
            if (yard != 0) {
                go_to_found_yard(c, w, yard, TradeCaravanActionToYard);
            } else {
                w->action_state = TradeCaravanActionLeaving;
                w->wait_ticks = 0;
                leave_city(c, w);
            }
        }
    }
    current(c)->animation_frame = 0;
}

void pharaoh_walker_trade_caravan_action_live(const PharaohTraderWalkerLive *c) /* 0x00491420 */
{
    const int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = current(c);
    const int32_t speed = walk_speed(c, w);
    int32_t dir;

    w->is_ghost = 0;
    w->terrain_usage = 3;
    if (++w->animation_frame >= 12) w->animation_frame = 0;
    w->cart_image_id = 0;
    switch (w->action_state) {
    case WalkerActionFighting:
        c->melee(c->user_data, id);
        break;
    case WalkerActionDying:
        c->corpse_tick(c->user_data, id);
        break;
    case TradeCaravanActionWaiting:
        caravan_wait(c, id);
        break;
    case TradeCaravanActionToYard:
        caravan_to_yard(c, id, speed);
        break;
    case TradeCaravanActionTrading:
        caravan_trade(c, id);
        break;
    case TradeCaravanActionLeaving:
        c->move(c->user_data, id, speed);
        w = current(c);
        if (w->direction == RouteReached) {
            w->action_state = TradeCaravanActionWaiting;
            w->state = WalkerDead;
        } else if (w->direction == RouteFinished) {
            c->detach_slot(c->user_data, id);
        } else if (w->direction == RouteLost) {
            w->state = WalkerDead;
        }
        break;
    case WalkerActionWaitingForFerry:
        w->animation_frame = 0;
        w->image_id = c->image_groups[CaravanGroup][0] + *c->image_direction + 1;
        if (++w->wait_ticks > 100) {
            w->wait_ticks = 0;
            if (c->queued_for_ferry(c->user_data, id) == 0) current(c)->action_state = TradeCaravanActionWaiting;
        }
        break;
    case WalkerActionOnFerry:
        w->image_id = 0;
        break;
    default:
        w->action_state = TradeCaravanActionWaiting;
        break;
    }
    w = current(c);
    dir = image_direction(c, w);
    if (w->action_state == WalkerActionDying) {
        w->image_id = c->image_groups[CaravanCorpseGroup][0] + c->corpse_offsets[w->wait_ticks / 2];
        return;
    }
    w->image_id = c->image_groups[CaravanGroup][0] + w->animation_frame * 8 + dir;
}

static void native_search(const PharaohTraderWalkerLive *c, int32_t id)
{
    PharaohWalkerQueryRecord *w = current(c);

    w->is_ghost = 1;
    if (++w->wait_ticks > 10) {
        int32_t yard;
        w->wait_ticks = 0;
        yard = c->yard_search(c->user_data, id, w->x, w->y, 0, -1);
        w = current(c);
        if (yard != 0) go_to_found_yard(c, w, yard, NativeTraderActionToYard);
        else w->state = WalkerDead;
    }
    w->animation_frame = 0;
}

static void native_trade(const PharaohTraderWalkerLive *c, int32_t id)
{
    PharaohWalkerQueryRecord *w = current(c);

    if (++w->wait_ticks > 10) {
        w->wait_ticks = 0;
        if (c->storage_can_export(c->user_data, id, w->owner, w->entertainment_building_id, 0) != 0) {
            int32_t resource;
            w = current(c);
            resource = c->trade_export(c->user_data, w->owner, w->entertainment_building_id, 0);
            c->record_bought(c->user_data, id, resource);
            w = current(c);
            w->reserved_06e[1] = (uint8_t)(w->reserved_06e[1] + 3);
        } else {
            int32_t yard;
            w = current(c);
            yard = c->yard_search(c->user_data, id, w->x, w->y, 0, -1);
            w = current(c);
            if (yard != 0) {
                go_to_found_yard(c, w, yard, NativeTraderActionToYard);
            } else {
                w->action_state = NativeTraderActionReturning;
                w->wait_ticks = 0;
                w->destination_x = w->source_x;
                w->destination_y = w->source_y;
            }
        }
    }
    w->animation_frame = 0;
}

void pharaoh_walker_native_trader_action_live(const PharaohTraderWalkerLive *c) /* 0x0049A150 */
{
    const int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = current(c);
    const int32_t speed = walk_speed(c, w);
    int32_t dir, cart;

    w->is_ghost = 0;
    w->terrain_usage = 0;
    if (++w->animation_frame >= 12) w->animation_frame = 0;
    w->cart_image_id = 0;
    switch (w->action_state) {
    case WalkerActionFighting:
        c->melee(c->user_data, id);
        break;
    case WalkerActionDying:
        c->corpse_tick(c->user_data, id);
        break;
    case NativeTraderActionSearching:
        native_search(c, id);
        break;
    case NativeTraderActionToYard:
        c->move(c->user_data, id, speed);
        w = current(c);
        if (w->direction == RouteReached) {
            w->action_state = NativeTraderActionTrading;
        } else if (w->direction == RouteFinished) {
            c->detach_slot(c->user_data, id);
        } else if (w->direction == RouteLost) {
            w->state = WalkerDead;
            w->is_ghost = 1;
        }
        w = current(c);
        if (c->buildings[w->entertainment_building_id].state != BuildingInUse) w->state = WalkerDead;
        break;
    case NativeTraderActionTrading:
        native_trade(c, id);
        break;
    case NativeTraderActionReturning:
        c->move(c->user_data, id, speed);
        w = current(c);
        if (w->direction == RouteReached) w->state = WalkerDead;
        else if (w->direction == RouteFinished) c->detach_slot(c->user_data, id);
        else if (w->direction == RouteLost) w->state = WalkerDead;
        break;
    default:
        w->action_state = NativeTraderActionSearching;
        break;
    }
    w = current(c);
    dir = image_direction(c, w);
    if (w->action_state == WalkerActionDying) {
        w->image_id = c->image_groups[NativeCorpseGroup][0] + c->corpse_offsets[w->wait_ticks / 2];
        w->cart_image_id = 0;
    } else {
        w->image_id = c->image_groups[NativeGroup][0] + w->animation_frame * 8 + dir;
    }
    cart = c->image_groups[NativeCartGroup][0] + w->resource_id * 8 + 8;
    w->cart_image_id = cart;
    if (cart != 0) {
        w->cart_image_id = cart + dir;
        w->cart_offset_x = c->cart_offsets[dir][0];
        w->cart_offset_y = c->cart_offsets[dir][1];
    }
}

/* ---- trade ship, type 20 ---- */

_Static_assert(offsetof(PharaohWalkerQueryRecord,dock_wait_ticks)==0x7b &&
    offsetof(PharaohWalkerQueryRecord,is_boat)==0x76 && offsetof(PharaohWalkerQueryRecord,reserved_07a)==0x7a &&
    offsetof(PharaohBuildingTypeRecord,runtime_value_b4)==0xb4 &&
    offsetof(PharaohBuildingTypeRecord,industry_orientation)==0xaa &&
    offsetof(PharaohBuildingTypeRecord,runtime_value_a7)==0xa7 &&
    offsetof(PharaohBuildingTypeRecord,farm_progress)==0x54, "trade ship layout");

enum { BlockedShipMessage = 0x72, DockSlots = 10,
    ShipMoveGroup = 162, ShipCorpseGroup = 163, ShipIdleGroup = 164,       /* 0x00F560C4..D4 */
    ShipSweptMoveGroup = 708, ShipSweptCorpseGroup = 709, ShipSweptIdleGroup = 710, /* 0x00F571D4..E4 */
    ShipSunkGroup = 588 /* 0x00F56E14 */ };

static PharaohWalkerQueryRecord *ship(const PharaohTradeShipLive *c)
{
    return &c->walkers[*c->current_walker];
}

static void ship_to_result(const PharaohTradeShipLive *c, PharaohWalkerQueryRecord *w)
{
    w->destination_x = (int16_t)*c->result_x;
    w->destination_y = (int16_t)*c->result_y;
}

static void ship_exit(const PharaohTradeShipLive *c, PharaohWalkerQueryRecord *w)
{
    w->action_state = TradeShipActionLeaving;
    w->wait_ticks = 0;
    w->destination_x = *c->river_exit_x;
    w->destination_y = *c->river_exit_y;
}

/* Claims a free dock, else a waiting position; 0 when neither was found. */
static int ship_claim_dock(const PharaohTradeShipLive *c, int32_t id)
{
    const int32_t dock = c->claim_dock(c->user_data, id);
    PharaohWalkerQueryRecord *w;

    if (dock == 0) return 0;
    c->water_next_to(c->user_data, c->buildings[dock].x, c->buildings[dock].y, c->buildings[dock].size);
    w = ship(c);
    w->entertainment_building_id = (int16_t)dock;
    w->action_state = TradeShipActionToDock;
    ship_to_result(c, w);
    return 1;
}

/* Queues the ship again by its dock registry slot; returns 1 when it leaves. */
static int ship_requeue(const PharaohTradeShipLive *c, int32_t id, int32_t dock)
{
    const uint8_t slot = (uint8_t)(c->dock_index(c->user_data, dock) + 1);
    PharaohWalkerQueryRecord *w = ship(c);

    (void)id;
    w->reserved_07a = slot;
    if (slot < DockSlots) {
        w->action_state = TradeShipActionWaiting;
        w->wait_ticks = 0;
        return 0;
    }
    ship_exit(c, w);
    return 1;
}

static void ship_wait(const PharaohTradeShipLive *c, int32_t id)
{
    PharaohWalkerQueryRecord *w = ship(c);

    w->is_ghost = 0;
    if (++w->wait_ticks > 20) {
        if (!ship_claim_dock(c, id)) {
            if (c->waiting_position(c->user_data, id) != 0) {
                w = ship(c);
                w->action_state = TradeShipActionToWaitingPoint;
                ship_to_result(c, w);
            } else {
                ship_exit(c, ship(c));
            }
        }
        ship(c)->wait_ticks = 0;
    }
    ship(c)->animation_frame = 0;
}

static void ship_waiting(const PharaohTradeShipLive *c, int32_t id)
{
    PharaohWalkerQueryRecord *w = ship(c);

    if (++w->wait_ticks > 40) {
        if (!ship_claim_dock(c, id)) {
            w = ship(c);
            if (c->walker_heads[w->grid_offset] != id && c->waiting_position(c->user_data, id) != 0) {
                w = ship(c);
                w->action_state = TradeShipActionToWaitingPoint;
                ship_to_result(c, w);
            }
        }
        ship(c)->wait_ticks = 0;
    }
    ship(c)->animation_frame = 0;
}

static void ship_moved(const PharaohTradeShipLive *c, int32_t id, int32_t speed)
{
    c->move(c->user_data, id, speed);
    ship(c)->high_layer_077 = 0;
}

static void ship_route_end(const PharaohTradeShipLive *c, int32_t id)
{
    PharaohWalkerQueryRecord *w = ship(c);

    if (w->direction == RouteFinished) c->detach_slot(c->user_data, id);
    else if (w->direction == RouteLost) w->state = WalkerDead;
}

static void ship_to_dock(const PharaohTradeShipLive *c, int32_t id, int32_t speed)
{
    PharaohWalkerQueryRecord *w;
    int32_t dock;

    ship_moved(c, id, speed);
    w = ship(c);
    if (w->direction == RouteReached) {
        w->action_state = TradeShipActionDocked;
    } else if (w->direction == RouteFinished) {
        c->detach_slot(c->user_data, id);
    } else if (w->direction == RouteLost) {
        w->state = WalkerDead;
        if (*c->blocked_messages == 0) {
            *c->event_popup = 1;
            c->post_message(c->user_data, BlockedShipMessage);
            ++*c->blocked_messages;
        }
    }
    dock = ship(c)->entertainment_building_id;
    if (c->buildings[dock].state != BuildingInUse) (void)ship_requeue(c, id, dock);
}

static void ship_docked(const PharaohTradeShipLive *c, int32_t id)
{
    const int32_t dock = ship(c)->entertainment_building_id;
    PharaohWalkerQueryRecord *w;

    if (c->assignment_invalid(c->user_data, id) != 0) {
        const uint8_t slot = (uint8_t)(c->dock_index(c->user_data, dock) + 1);
        w = ship(c);
        w->reserved_07a = slot;
        w->dock_wait_ticks = 0;
        if (slot < DockSlots) {
            w->action_state = TradeShipActionWaiting;
            w->wait_ticks = 0;
        } else {
            ship_exit(c, w);
            c->buildings[dock].runtime_value_b4 = 0;
        }
    } else if (c->can_leave_dock(c->user_data, id) != 0) {
        c->buildings[dock].farm_progress = 0;
        c->buildings[dock].runtime_value_a7 = 0;
        ship(c)->dock_wait_ticks = 0;
        if (ship_requeue(c, id, dock)) c->buildings[dock].runtime_value_b4 = 0;
    }
    w = ship(c);
    switch (c->buildings[dock].industry_orientation) {
    case 0: w->direction = 2; break;
    case 1: w->direction = 4; break;
    case 2: w->direction = 6; break;
    default: w->direction = 0; break;
    }
    *c->blocked_messages = 0;
    w->animation_frame = 0;
}

void pharaoh_walker_trade_ship_action_live(const PharaohTradeShipLive *c) /* 0x00491A90 */
{
    const int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = ship(c);
    const int32_t speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    const int32_t dock = w->entertainment_building_id;
    int moving = 1, swept;
    int32_t dir;

    if (dock != 0 && c->buildings[dock].runtime_value_b4 == id) {
        PharaohBuildingTypeRecord *b = &c->buildings[dock];
        c->water_next_to(c->user_data, b->x, b->y, b->size);
        w = ship(c);
        b->runtime_value_b4 = *c->result_x == w->destination_x && *c->result_y == w->destination_y ?
            (int16_t)id : 0;
    }
    w->is_ghost = 0;
    w->is_boat = 1;
    if (++w->animation_frame >= 12) w->animation_frame = 0;
    w->cart_image_id = 0;
    switch (w->action_state) {
    case WalkerActionFighting:
        c->melee(c->user_data, id);
        break;
    case WalkerActionDying:
        c->corpse_tick(c->user_data, id);
        break;
    case TradeShipActionWaiting:
        moving = 0;
        ship_wait(c, id);
        break;
    case TradeShipActionToWaitingPoint:
        ship_moved(c, id, speed);
        if (ship(c)->direction == RouteReached) ship(c)->action_state = TradeShipActionAtWaitingPoint;
        else ship_route_end(c, id);
        break;
    case TradeShipActionAtWaitingPoint:
        moving = 0;
        ship_waiting(c, id);
        break;
    case TradeShipActionToDock:
        ship_to_dock(c, id, speed);
        break;
    case TradeShipActionDocked:
        moving = 0;
        ship_docked(c, id);
        break;
    case TradeShipActionLeaving:
        ship_moved(c, id, speed);
        w = ship(c);
        if (w->direction == RouteReached) {
            w->action_state = TradeShipActionWaiting;
            w->state = WalkerDead;
        } else {
            ship_route_end(c, id);
        }
        break;
    default:
        w->action_state = TradeShipActionWaiting;
        moving = 0;
        break;
    }
    w = ship(c);
    dir = (int8_t)w->direction < 8 ? (int8_t)w->direction : (int8_t)w->previous_direction;
    dir -= *c->orientation;
    *c->image_direction = dir;
    if (dir < 0) *c->image_direction = dir + 8;
    if (w->action_state == WalkerActionDying) {
        if (w->wait_ticks < 33) {
            swept = (uint8_t)c->sweep_passed(c->user_data, w->x, w->y) != 0;
            w = ship(c);
            w->image_id = c->image_groups[swept ? ShipSweptCorpseGroup : ShipCorpseGroup][0] +
                w->wait_ticks / 3 + *c->image_direction / 8;
        } else {
            int32_t sunk = w->wait_ticks - 33;
            if (sunk >= 23) sunk = 22;
            w->image_id = c->image_groups[ShipSunkGroup][0] + sunk;
        }
        return;
    }
    swept = (uint8_t)c->sweep_passed(c->user_data, w->x, w->y) != 0;
    w = ship(c);
    if (moving) {
        w->image_id = c->image_groups[swept ? ShipSweptMoveGroup : ShipMoveGroup][0] +
            w->animation_frame / 3 * 8 + *c->image_direction;
    } else {
        w->image_id = c->image_groups[swept ? ShipSweptIdleGroup : ShipIdleGroup][0] + *c->image_direction;
    }
}

/* ---- dock pusher, type 38 ---- */

_Static_assert(offsetof(PharaohBuildingTypeRecord,dock_walker_ids)==0xae &&
    offsetof(PharaohBuildingTypeRecord,building_type)==0x10 &&
    offsetof(PharaohWalkerQueryRecord,building_id)==0x5a, "dock pusher layout");

enum { TradeShip = 20, Dock = 0x4b, DockUpgraded = 0x4c,
    DockRiver = 0xc0, StorageYardType = 0x48, StorageYardSpaceType = 0xc1, Navigable = 0x40,
    DockGroup = 165, DockCorpseGroup = 166 /* 0x00F560DC, 0x00F560E4 */ };

static PharaohWalkerQueryRecord *pusher(const PharaohDockPusherLive *c)
{
    return &c->walkers[*c->current_walker];
}

static int dock_heavy_cart(uint8_t resource)
{
    return resource == ResourceBricks || resource == ResourcePlainStone || resource == ResourceLimestone || resource == ResourceGranite ||
        resource == ResourceSandstone || resource == ResourceMarble;
}

static int32_t pusher_ship_city(const PharaohDockPusherLive *c, int32_t ship)
{
    return ship != 0 ? c->walkers[ship].reserved_06e[0] : 0;
}

static void pusher_return(PharaohWalkerQueryRecord *w)
{
    w->action_state = DockerActionReturning;
    w->wait_ticks = 0;
    w->destination_x = w->source_x;
    w->destination_y = w->source_y;
}

static void pusher_moved(const PharaohDockPusherLive *c, int32_t id, int32_t speed)
{
    c->cart_image(c->user_data, id);
    c->move(c->user_data, id, speed);
}

static void pusher_target_check(const PharaohDockPusherLive *c)
{
    PharaohWalkerQueryRecord *w = pusher(c);
    if (c->buildings[w->entertainment_building_id].state != BuildingInUse) w->state = WalkerDead;
}

static void pusher_wait_unload(const PharaohDockPusherLive *c, int32_t id, PharaohBuildingTypeRecord *dock)
{
    PharaohWalkerQueryRecord *w = pusher(c);

    w->cart_image_id = 0;
    w->animation_frame = 0;
    if (dock->farm_progress <= 0) {
        dock->farm_progress = (int16_t)id;
        w->wait_ticks = 0;
    }
    if (dock->farm_progress == id) {
        ++w->wait_ticks;
        dock->runtime_value_a7 = 120;
        if (w->wait_ticks < 80) return;
        w->action_state = DockerActionToImportYard;
        w->wait_ticks = 0;
        c->cart_image(c->user_data, id);
        dock->farm_progress = 0;
    } else {
        int found = 0;
        for (int k = 0; k < 3; ++k) {
            const int32_t other = dock->dock_walker_ids[k];
            const PharaohWalkerQueryRecord *o;
            if (other == 0) continue;
            o = &c->walkers[other];
            if (o->state == BuildingInUse && (o->action_state == DockerActionWaitingToUnload ||
                    o->action_state == DockerActionWaitingToLoad) && dock->farm_progress == other) found = 1;
        }
        if (found != 1) dock->farm_progress = 0;
    }
}

static void pusher_wait_load(const PharaohDockPusherLive *c, int32_t id, PharaohBuildingTypeRecord *dock)
{
    PharaohWalkerQueryRecord *w;

    c->cart_image(c->user_data, id);
    w = pusher(c);
    if (dock->farm_progress <= 0) {
        dock->farm_progress = (int16_t)id;
        w->wait_ticks = 0;
    }
    if (dock->farm_progress == id) {
        dock->runtime_value_a7 = 120;
        if (++w->wait_ticks >= 80) {
            w->action_state = DockerActionIdle;
            w->wait_ticks = 0;
            w->image_id = 0;
            w->cart_image_id = 0;
            dock->farm_progress = 0;
        }
    }
    if (++w->wait_ticks >= 20) {
        w->action_state = DockerActionIdle;
        w->wait_ticks = 0;
    }
    w->animation_frame = 0;
}

static void pusher_unload_at_yard(const PharaohDockPusherLive *c, int32_t id, int32_t dock_id,
    const PharaohBuildingTypeRecord *dock)
{
    PharaohWalkerQueryRecord *w;

    c->cart_image(c->user_data, id);
    w = pusher(c);
    if (++w->wait_ticks > 10) {
        const int32_t ship = dock->runtime_value_b4, city = pusher_ship_city(c, ship);
        const int32_t yard = w->entertainment_building_id;
        const int16_t type = c->buildings[yard].building_type;
        if ((type == StorageYardType || type == StorageYardSpaceType) &&
                c->buy_into_yard(c->user_data, yard, w->resource_id, city, ship) != 0) {
            w = pusher(c);
            pusher_return(w);
            w->resource_id = 0;
            c->export_destination(c->user_data, dock_id);
        } else {
            pusher_return(pusher(c));
        }
        pusher(c)->wait_ticks = 0;
    }
    pusher(c)->animation_frame = 0;
}

static void pusher_load_at_yard(const PharaohDockPusherLive *c, int32_t id, int32_t dock_id,
    const PharaohBuildingTypeRecord *dock)
{
    const int32_t ship = dock->runtime_value_b4;
    int32_t city;
    PharaohWalkerQueryRecord *w;

    c->cart_image(c->user_data, id);
    city = pusher_ship_city(c, ship);
    w = pusher(c);
    if (++w->wait_ticks > 10) {
        pusher_return(w);
        w->wait_ticks = 0;
        if (c->sell_from_yard(c->user_data, w->entertainment_building_id, w->resource_id, city,
                ship) != 0) {
            pusher(c)->action_state = DockerActionToShip;
        } else {
            c->export_destination(c->user_data, dock_id);
        }
    }
    pusher(c)->animation_frame = 0;
}

void pharaoh_walker_dock_pusher_action_live(const PharaohDockPusherLive *c) /* 0x00494F70 */
{
    const int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = pusher(c);
    const int32_t speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    const int32_t dock_id = w->building_id;
    PharaohBuildingTypeRecord *dock = &c->buildings[dock_id];
    int32_t dir;

    if (++w->animation_frame >= 12) w->animation_frame = 0;
    w->cart_image_id = 0;
    w->is_ghost = 0;
    if (dock->state != BuildingInUse) w->state = WalkerDead;
    if (dock->building_type != Dock && dock->building_type != DockUpgraded &&
        dock->building_type != DockRiver) w->state = WalkerDead;
    if (dock->runtime_value_a7 != 0) --dock->runtime_value_a7;
    if (dock->runtime_value_b4 != 0) {
        const PharaohWalkerQueryRecord *ship = &c->walkers[dock->runtime_value_b4];
        if (ship->state != BuildingInUse || ship->type != TradeShip || ship->action_state == TradeShipActionLeaving)
            dock->runtime_value_b4 = 0;
    }
    w->terrain_usage = 1;
    switch (w->action_state) {
    case WalkerActionFighting:
        c->melee(c->user_data, id);
        break;
    case WalkerActionDying:
        c->corpse_tick(c->user_data, id);
        break;
    case DockerActionIdle:
        w->resource_id = 0;
        w->cart_image_id = 0;
        if (c->import_destination(c->user_data, dock_id) == 0)
            c->export_destination(c->user_data, dock_id);
        w = pusher(c);
        w->animation_frame = 0;
        if ((c->terrain[w->grid_offset] & Navigable) == 0) w->state = WalkerDead;
        break;
    case DockerActionWaitingToUnload:
        pusher_wait_unload(c, id, dock);
        break;
    case DockerActionWaitingToLoad:
        pusher_wait_load(c, id, dock);
        break;
    case DockerActionToImportYard:
        pusher_moved(c, id, speed);
        w = pusher(c);
        if (w->direction == RouteReached) w->action_state = DockerActionUnloadingAtYard;
        else if (w->direction == RouteFinished) c->detach_slot(c->user_data, id);
        else if (w->direction == RouteLost) w->state = WalkerDead;
        pusher_target_check(c);
        break;
    case DockerActionToExportYard:
        pusher_moved(c, id, speed);
        w = pusher(c);
        if (w->direction == RouteReached) w->action_state = DockerActionLoadingAtYard;
        else if (w->direction == RouteFinished) c->detach_slot(c->user_data, id);
        else if (w->direction == RouteLost) w->state = WalkerDead;
        pusher_target_check(c);
        break;
    case DockerActionToShip:
        pusher_moved(c, id, speed);
        w = pusher(c);
        if (w->direction == RouteReached) {
            w->action_state = DockerActionWaitingToLoad;
            w->wait_ticks = 0;
        } else if (w->direction == RouteFinished) {
            c->detach_slot(c->user_data, id);
        } else if (w->direction == RouteLost) {
            w->state = WalkerDead;
        }
        pusher_target_check(c);
        break;
    case DockerActionUnloadingAtYard:
        pusher_unload_at_yard(c, id, dock_id, dock);
        break;
    case DockerActionLoadingAtYard:
        pusher_load_at_yard(c, id, dock_id, dock);
        break;
    case DockerActionReturning:
        pusher_moved(c, id, speed);
        w = pusher(c);
        if (w->direction == RouteReached) w->action_state = DockerActionIdle;
        else if (w->direction == RouteFinished) c->detach_slot(c->user_data, id);
        else if (w->direction == RouteLost) w->state = WalkerDead;
        break;
    case WalkerActionWaitingForFerry:
        w->image_id = c->image_groups[DockGroup][0] + *c->image_direction + 1;
        w->animation_frame = 0;
        c->cart_image(c->user_data, id);
        w = pusher(c);
        if (++w->wait_ticks > 100) {
            w->wait_ticks = 0;
            if (c->queued_for_ferry(c->user_data, id) == 0) pusher(c)->action_state = DockerActionIdle;
        }
        break;
    case WalkerActionOnFerry:
        w->image_id = 0;
        if (w->cart_image_id != 0) w->cart_image_id = 0;
        break;
    default:
        w->action_state = DockerActionIdle;
        break;
    }
    w = pusher(c);
    dir = (int8_t)w->direction < 8 ? (int8_t)w->direction : (int8_t)w->previous_direction;
    dir -= *c->orientation;
    *c->image_direction = dir;
    if (dir < 0) *c->image_direction = dir += 8;
    if (w->action_state == WalkerActionDying) {
        w->image_id = c->image_groups[DockCorpseGroup][0] + c->corpse_offsets[w->wait_ticks / 2];
        w->cart_image_id = 0;
    } else if (w->action_state != WalkerActionOnFerry) {
        w->image_id = c->image_groups[DockGroup][0] + w->animation_frame * 8 + dir;
    }
    if (w->cart_image_id == 0) {
        w->image_id = 0; /* the pusher is drawn only with its cart (0x00495814) */
    } else {
        int32_t index = dir;
        w->cart_image_id += dir;
        if (dock_heavy_cart(w->resource_id)) {
            index += 4;
            if (index >= 8) index -= 8;
        }
        w->cart_offset_x = c->cart_offsets[index][0];
        w->cart_offset_y = c->cart_offsets[index][1];
    }
}
