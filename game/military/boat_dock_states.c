#include "pharaoh/military/boat_dock_states.h"
#include "pharaoh/walker/walker_motion_ids.h"

/* Complete hot-C translation of native 0x004A4950. */
void pharaoh_boat_move_to_dock(PharaohBoatDockContext *context,
    int32_t walker_id, int32_t *moving)
{
    PharaohWalkerQueryRecord *boat = &context->walkers[walker_id];
    const int32_t building_id = boat->building_id;
    if (boat->x == boat->destination_x && boat->y == boat->destination_y)
        boat->direction = WalkerDirectionArrived;
    else
        context->move_ticks(context->user_data, walker_id,
            context->properties[boat->type].speed);

    if (boat->direction == WalkerDirectionReroute || boat->direction == WalkerDirectionLost) {
        context->remove_route(context->user_data, walker_id);
    } else if (boat->direction == WalkerDirectionArrived) {
        *moving = 0;
        if (boat->action_state != TransportShipActionHoldingPosition &&
            boat->action_state != TransportShipActionSailingToDock &&
            context->is_docked(context->user_data, walker_id)) {
            boat->action_state = TransportShipActionEvading;
            boat->transport_order_15c = 16;
        }
    }
    if (building_id) {
        PharaohBoatDockBuilding *dock = &context->buildings[building_id];
        context->water_tile_next_to(context->user_data, dock->x, dock->y, dock->size);
        dock->docked_boat_id = (int16_t)(*context->map_result_x == boat->x &&
            *context->map_result_y == boat->y ? walker_id : 0);
    }
}

/* Complete hot-C translation of native 0x004A4A80, including all eight
 * escape-offset cases and the wrapping signed WORD wait counter. */
void pharaoh_boat_evade(PharaohBoatDockContext *context,
    int32_t walker_id, int32_t *moving)
{
    static const int32_t escape[8][6] = {
        { 0, -10, 10, -10, -10, -10 },
        { 0, -10, 10, -10, 10, 0 },
        { 10, -10, 10, 0, 10, 10 },
        { 10, 0, 10, 10, 0, 10 },
        { 10, 10, 0, 10, -10, 10 },
        { 0, 10, -10, 0, -10, 10 },
        { -10, 0, -10, 10, -10, -10 },
        { -10, 0, -10, -10, 0, -10 }
    };
    PharaohWalkerQueryRecord *boat = &context->walkers[walker_id];
    if (boat->transport_order_15c == 9) {
        pharaoh_boat_move_to_dock(context, walker_id, moving);
        if (boat->direction == WalkerDirectionArrived) {
            boat->transport_order_15c = 16;
            *moving = 0;
        }
        return;
    }
    if (boat->transport_order_15c != 16) return;
    *moving = 0;
    boat->wait_ticks = (int16_t)((uint16_t)boat->wait_ticks + 1u);
    if (boat->wait_ticks < 75) return;
    boat->wait_ticks = 0;
    const int32_t enemy_id = context->find_closest(context->user_data,
        walker_id, 18, 0);
    if (enemy_id == 0) return;
    const PharaohWalkerQueryRecord *enemy = &context->walkers[enemy_id];
    uint32_t direction = (uint8_t)context->general_direction(
        context->user_data, enemy->x, enemy->y, boat->x, boat->y);
    if (direction > 6) direction = 7;
    const int32_t *offsets = escape[direction];
    int32_t x, y;
    context->pick_escape_point(context->user_data, &x, &y,
        offsets[0], offsets[1], offsets[2], offsets[3], offsets[4], offsets[5],
        walker_id);
    boat->destination_x = (int16_t)x;
    boat->destination_y = (int16_t)y;
    context->remove_route(context->user_data, walker_id);
    boat->transport_order_15c = 9;
    boat->animation_frame = 0;
}
