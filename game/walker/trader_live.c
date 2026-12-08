#include "pharaoh/walker/trader_live.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,entertainment_building_id)==0x5e &&
    offsetof(PharaohWalkerQueryRecord,is_ghost)==0x65 && offsetof(PharaohWalkerQueryRecord,reserved_06e)==0x6e &&
    offsetof(PharaohWalkerQueryRecord,terrain_usage)==0x72 &&
    offsetof(PharaohWalkerQueryRecord,destination_payload_074)==0x74 &&
    offsetof(PharaohWalkerQueryRecord,transport_state_154)==0x154 &&
    offsetof(PharaohWalkerQueryRecord,cart_image_id)==0x180 &&
    offsetof(PharaohBuildingTypeRecord,road_access_x)==0x26 &&
    offsetof(PharaohBuildingTypeRecord,num_workers)==0x40, "trader layout");

enum { WalkerDead = 2, BuildingInUse = 1, Corpse = 4, Melee = 5, Hidden = 6, Ferry = 7,
    RouteReached = 8, RouteFinished = 9, RouteLost = 10, PlayerStride = 0x49d8, PlayerExit = 0x2780,
    TraderStride = 106, TraderRoute = 4,
    /* caravan, type 19 */
    CaravanWait = 8, CaravanToYard = 9, CaravanTrade = 10, CaravanLeave = 11,
    CaravanGroup = 597, CaravanCorpseGroup = 598, /* 0x00F56E5C, 0x00F56E64 */
    /* native trader, type 58 */
    NativeToYard = 8, NativeReturn = 9, NativeSearch = 10, NativeTrade = 11,
    NativeGroup = 82, NativeCorpseGroup = 83, NativeCartGroup = 53 /* 0x00F55E44, 0x00F55E4C, 0x00F55D5C */ };

static PharaohWalkerQueryRecord *current(const PharaohTraderWalkerLive *c)
{
    return &c->walkers[*c->current_walker];
}

static int32_t walk_speed(const PharaohTraderWalkerLive *c, const PharaohWalkerQueryRecord *w)
{
    return c->walker_type_stats[w->type * 14 + 7];
}

static void leave_city(const PharaohTraderWalkerLive *c, PharaohWalkerQueryRecord *w)
{
    const int16_t *exit = (const int16_t *)(const void *)
        (c->players + *c->current_player * PlayerStride + PlayerExit); /* 0x00EA3FF0 */
    w->destination_x = exit[0];
    w->destination_y = exit[1];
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
            w->action_state = CaravanToYard;
            w->wait_ticks = 0;
            w->destination_x = c->buildings[yard].road_access_x;
            w->destination_y = c->buildings[yard].road_access_y;
        } else {
            w->action_state = CaravanLeave;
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
        w->action_state = CaravanTrade;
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
        w->action_state = CaravanWait;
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
        if (resource != 0) {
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
        if (resource != 0) {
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
                go_to_found_yard(c, w, yard, CaravanToYard);
            } else {
                w->action_state = CaravanLeave;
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
    case Melee:
        c->melee(c->user_data, id);
        break;
    case Corpse:
        c->corpse_tick(c->user_data, id);
        break;
    case CaravanWait:
        caravan_wait(c, id);
        break;
    case CaravanToYard:
        caravan_to_yard(c, id, speed);
        break;
    case CaravanTrade:
        caravan_trade(c, id);
        break;
    case CaravanLeave:
        c->move(c->user_data, id, speed);
        w = current(c);
        if (w->direction == RouteReached) {
            w->action_state = CaravanWait;
            w->state = WalkerDead;
        } else if (w->direction == RouteFinished) {
            c->detach_slot(c->user_data, id);
        } else if (w->direction == RouteLost) {
            w->state = WalkerDead;
        }
        break;
    case Ferry:
        w->animation_frame = 0;
        w->image_id = c->image_groups[CaravanGroup][0] + *c->image_direction + 1;
        if (++w->wait_ticks > 100) {
            w->wait_ticks = 0;
            if (c->queued_for_ferry(c->user_data, id) == 0) current(c)->action_state = CaravanWait;
        }
        break;
    case Hidden:
        w->image_id = 0;
        break;
    default:
        w->action_state = CaravanWait;
        break;
    }
    w = current(c);
    dir = image_direction(c, w);
    if (w->action_state == Corpse) {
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
        if (yard != 0) go_to_found_yard(c, w, yard, NativeToYard);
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
                go_to_found_yard(c, w, yard, NativeToYard);
            } else {
                w->action_state = NativeReturn;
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
    case Melee:
        c->melee(c->user_data, id);
        break;
    case Corpse:
        c->corpse_tick(c->user_data, id);
        break;
    case NativeSearch:
        native_search(c, id);
        break;
    case NativeToYard:
        c->move(c->user_data, id, speed);
        w = current(c);
        if (w->direction == RouteReached) {
            w->action_state = NativeTrade;
        } else if (w->direction == RouteFinished) {
            c->detach_slot(c->user_data, id);
        } else if (w->direction == RouteLost) {
            w->state = WalkerDead;
            w->is_ghost = 1;
        }
        w = current(c);
        if (c->buildings[w->entertainment_building_id].state != BuildingInUse) w->state = WalkerDead;
        break;
    case NativeTrade:
        native_trade(c, id);
        break;
    case NativeReturn:
        c->move(c->user_data, id, speed);
        w = current(c);
        if (w->direction == RouteReached) w->state = WalkerDead;
        else if (w->direction == RouteFinished) c->detach_slot(c->user_data, id);
        else if (w->direction == RouteLost) w->state = WalkerDead;
        break;
    default:
        w->action_state = NativeSearch;
        break;
    }
    w = current(c);
    dir = image_direction(c, w);
    if (w->action_state == Corpse) {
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
