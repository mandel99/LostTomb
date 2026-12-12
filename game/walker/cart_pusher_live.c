#include "pharaoh/walker/cart_pusher_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/commerce/resource_ids.h"
#include "pharaoh/building/building_type_ids.h"

#include <string.h>
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/simulation/flood_state_ids.h"

enum {
    GroupWalk = 82,  /* 0x00F55E44 */
    GroupDeath = 83, /* 0x00F55E4C */
    BuildingInUse = 1,
    WalkerDead = 2
};

/* Native 0x005DC23C: cart offset from the pusher, by image direction. */
static const int8_t cart_offsets[8][2] = {
    {13, -7}, {18, -1}, {12, 7}, {0, 11}, {-13, 6}, {-18, -1}, {-13, -7}, {0, -12}};

static PharaohWalkerQueryRecord *current(const PharaohCartPusherLive *c)
{
    return &c->walkers[*c->current_walker];
}

/* Resources 0x0C, 0x18-0x1A, 0x1E and 0x23 sit on the far side of the cart. */
static int cart_reversed(uint8_t resource)
{
    switch (resource) {
    case ResourceBricks: case ResourcePlainStone: case ResourceLimestone: case ResourceGranite: case ResourceSandstone: case ResourceMarble: return 1;
    default: return 0;
    }
}

static const PharaohScenarioPlayerRuntime *player(const PharaohCartPusherLive *c)
{
    return (const PharaohScenarioPlayerRuntime *)(const void *)c->players + *c->current_player;
}

/* Direction 9: the route ended; stand still unless the tile is a ferry landing. */
static void route_ended(const PharaohCartPusherLive *c)
{
    PharaohWalkerQueryRecord *w;
    c->remove_route(c->user_data, *c->current_walker);
    w = current(c);
    if (c->land_routing[w->grid_offset] != 2) w->action_state = CartPusherActionWaiting;
    w->wait_ticks = 0;
}

static void check_destination(const PharaohCartPusherLive *c)
{
    PharaohWalkerQueryRecord *w = current(c);
    if (c->buildings[w->entertainment_building_id].state != BuildingInUse) w->state = WalkerDead;
}

/* Push towards a storage yard, granary, other building or recruiter. */
static void push_cart(const PharaohCartPusherLive *c, int32_t speed, uint8_t arrived,
    uint8_t blocked_action, int destination_check)
{
    PharaohWalkerQueryRecord *w;
    c->cart_image(c->user_data, *c->current_walker);
    c->move_ticks(c->user_data, *c->current_walker, speed);
    w = current(c);
    if (w->direction == WalkerDirectionArrived) w->action_state = arrived;
    else if (w->direction == WalkerDirectionReroute) route_ended(c);
    else if (w->direction == WalkerDirectionLost) {
        if (blocked_action != 0) {
            w->action_state = blocked_action;
            w->wait_ticks = 0;
        } else {
            w->state = WalkerDead;
        }
    }
    if (destination_check) check_destination(c);
}

/* Unload after `delay` ticks; returns 1 when the unload ran. */
static int unload_ready(const PharaohCartPusherLive *c, int16_t delay)
{
    PharaohWalkerQueryRecord *w;
    c->cart_image(c->user_data, *c->current_walker);
    w = current(c);
    ++w->wait_ticks;
    return w->wait_ticks > delay;
}

static void choose_destination(const PharaohCartPusherLive *c, int32_t network)
{
    const int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = current(c);
    const PharaohBuildingTypeRecord *home = &c->buildings[w->building_id];
    const int32_t resource = home->resource_id;
    const uint16_t trade = (uint16_t)player(c)->trade_status[resource];
    uint32_t target;
    *c->understaffed = 0;
    if (player(c)->resource_stockpiled[resource] == 0 && trade != 2 && trade != 4)
        c->remove_route(c->user_data, id);
    target = c->choose_destination(c->user_data, *c->current_walker, network);
    w = current(c);
    w->wait_ticks = 0;
    if (target == 0) {
        w->reserved_066[0] = *c->understaffed != 0 ? 2 : 1;
        w->animation_frame = 0;
        return;
    }
    switch (c->buildings[target].building_type) {
    case BuildingGranary: case BuildingGranaryUp: w->action_state = CartPusherActionToGranary; break;
    case BuildingStorageYard: case BuildingStorageRoom: case BuildingStorageYardUp: w->action_state = CartPusherActionToStorageYard; break;
    case BuildingRecruiter: w->action_state = CartPusherActionToRecruiter; break;
    default: w->action_state = CartPusherActionToWorkshop; break;
    }
    w->destination_x = (int16_t)*c->result_x;
    w->destination_y = (int16_t)*c->result_y;
    w->animation_frame = 0;
}

static void wait_for_destination(const PharaohCartPusherLive *c, int32_t grid, int32_t network)
{
    PharaohWalkerQueryRecord *w = current(c);
    const int32_t id = *c->current_walker;
    const int32_t home_id = w->building_id;
    const int8_t routing = (int8_t)c->land_routing[grid];
    const PharaohBuildingTypeRecord *home;
    c->cart_image(c->user_data, id);
    w = current(c);
    if (routing < 0 || routing > 2) w->state = WalkerDead;
    home = &c->buildings[home_id];
    if (home->state != BuildingInUse ||
        (home->walker_id != *c->current_walker && home->shipwright_boat_id != *c->current_walker))
        w->state = WalkerDead;
    if (++w->wait_ticks > 30) choose_destination(c, network);
    else w->animation_frame = 0;
}

void pharaoh_walker_cart_pusher_action_live(const PharaohCartPusherLive *c)
{
    PharaohWalkerQueryRecord *w = current(c);
    const int32_t speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    const int32_t grid = w->grid_offset;
    int32_t network, direction, amount;

    if (++w->animation_frame >= 12) w->animation_frame = 0;
    w->cart_image_id = 0;
    w->terrain_usage = 1;
    network = c->road_networks[grid];
    switch (w->action_state) {
    case WalkerActionFighting:
        c->melee(c->user_data, *c->current_walker);
        break;
    case WalkerActionDying:
        c->corpse_tick(c->user_data, *c->current_walker);
        break;
    case CartPusherActionWaiting:
        wait_for_destination(c, grid, network);
        break;
    case CartPusherActionToStorageYard:
        push_cart(c, speed, CartPusherActionAtStorageYard, 0, 1);
        break;
    case CartPusherActionToGranary:
        push_cart(c, speed, CartPusherActionAtGranary, CartPusherActionWaiting, 1);
        break;
    case CartPusherActionToWorkshop:
        push_cart(c, speed, CartPusherActionAtWorkshop, 0, 0);
        break;
    case CartPusherActionToRecruiter:
        push_cart(c, speed, CartPusherActionAtRecruiter, 0, 0);
        break;
    case CartPusherActionAtStorageYard:
        if (unload_ready(c, 10)) {
            w = current(c);
            (void)c->follow_link(c->user_data, w->entertainment_building_id);
            w = current(c);
            amount = c->storage_deliver(c->user_data, w->owner, w->entertainment_building_id,
                w->resource_id, (int16_t)w->destination_payload_074);
            c->finish(c->user_data, amount, *c->current_walker, network);
        }
        current(c)->animation_frame = 0;
        break;
    case CartPusherActionAtGranary:
        if (unload_ready(c, 5)) {
            w = current(c);
            amount = c->granary_add(c->user_data, w->entertainment_building_id, w->resource_id, 1,
                (int16_t)w->destination_payload_074);
            c->finish(c->user_data, amount, *c->current_walker, network);
        }
        current(c)->animation_frame = 0;
        break;
    case CartPusherActionAtWorkshop:
        if (unload_ready(c, 5)) {
            w = current(c);
            amount = c->workshop_add(c->user_data, w->entertainment_building_id,
                (int16_t)w->destination_payload_074, w->resource_id);
            c->finish(c->user_data, amount, *c->current_walker, network);
        }
        current(c)->animation_frame = 0;
        break;
    case CartPusherActionAtRecruiter:
        if (unload_ready(c, 5)) {
            w = current(c);
            amount = c->recruiter_add(c->user_data, w->entertainment_building_id,
                (int16_t)w->destination_payload_074, w->resource_id);
            c->finish(c->user_data, amount, *c->current_walker, network);
        }
        current(c)->animation_frame = 0;
        break;
    case CartPusherActionReturning: {
        const int32_t home = w->building_id;
        if (c->is_farm(c->user_data, home) && c->farm_occupied(c->user_data, home) &&
            (*c->flood_state == FloodStateImminent || *c->flood_state == FloodStateRising || *c->flood_state == FloodStateCrest)) {
            c->remove_route(c->user_data, *c->current_walker);
            current(c)->state = WalkerDead;
            return;
        }
        c->cart_image(c->user_data, *c->current_walker);
        c->move_ticks(c->user_data, *c->current_walker, speed);
        w = current(c);
        if (w->direction == WalkerDirectionArrived) {
            w->action_state = CartPusherActionWaiting;
            w->state = WalkerDead;
        } else if (w->direction == WalkerDirectionReroute) {
            c->remove_route(c->user_data, *c->current_walker);
        } else if (w->direction == WalkerDirectionLost) {
            w->state = WalkerDead;
        }
        break;
    }
    case WalkerActionWaitingForFerry:
        w->animation_frame = 0;
        c->cart_image(c->user_data, *c->current_walker);
        w = current(c);
        w->image_id = c->image_groups[GroupWalk][0] + *c->image_direction + 1;
        if (++w->wait_ticks > 100) {
            w->wait_ticks = 0;
            if (!c->queued_for_ferry(c->user_data, *c->current_walker)) current(c)->action_state = CartPusherActionWaiting;
        }
        break;
    case WalkerActionOnFerry:
        w->image_id = 0;
        if (w->cart_image_id != 0) w->cart_image_id = 0;
        break;
    default:
        w->action_state = CartPusherActionWaiting;
        break;
    }

    w = current(c);
    direction = (int8_t)w->direction < 8 ? (int8_t)w->direction : (int8_t)w->previous_direction;
    direction -= *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) {
        direction += 8;
        *c->image_direction = direction;
    }
    if (w->action_state == WalkerActionDying) {
        w->image_id = c->corpse_offsets[w->wait_ticks / 2] + c->image_groups[GroupDeath][0];
        w->cart_image_id = 0;
    } else if (w->action_state != WalkerActionOnFerry) {
        w->image_id = c->image_groups[GroupWalk][0] + w->animation_frame * 8 + direction;
    }
    if (w->cart_image_id != 0) {
        w->cart_image_id += direction;
        if (cart_reversed(w->resource_id) || (w->resource_id == ResourceNone && cart_reversed(w->reserved_07a))) {
            direction += 4;
            if (direction >= 8) direction -= 8;
        }
        w->cart_offset_x = cart_offsets[direction][0];
        w->cart_offset_y = cart_offsets[direction][1];
    }
}
