#include "pharaoh/military/transport_boats.h"

enum {
    ShipDirectionArrived = 8, ShipDirectionReroute = 9, ShipDirectionLost = 10,
    WalkerActionCorpse = 4, SoldierActionOnShip = 0x12,
    TransportActionSailing = 9, TransportActionEvading = 10,
    TransportActionGoingToLegion = 12, TransportActionDocked = 15,
    WalkerStateDead = 2, TransportDrownTick = 2,
    FormationMaximumWalkers = 16, CrossCountryScale = 15,
    TransportFaceEnemyWait = 20, NearestEnemyKind = 5
};

/* Complete C translation of Pharaoh.exe 0x0040B5E0. */
__declspec(noinline) int32_t pharaoh_formation_legion_is_on_ship(
    const int16_t formation_walkers[16],
    const PharaohWalkerQueryRecord *walkers)
{
    int32_t index;
    for (index = 0; index < 16; ++index) {
        const int32_t walker_id = formation_walkers[index];
        if (walker_id == 0) return 0;
        if (walkers[walker_id].action_state == 0x12) return 1;
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004A43F0. */
__declspec(noinline) int32_t pharaoh_transport_legion_ready(const PharaohTransportContext *c,
    int32_t walker_id)
{
    const int32_t formation_id = c->walkers[walker_id].ship_formation_id;
    const PharaohTransportFormation *legion;
    int32_t count, ready = 0;
    if (formation_id <= 0)
        return 0;
    legion = &c->formations[formation_id];
    count = legion->num_walkers;
    for (int32_t i = 0; i < count && legion->walkers[i] != 0; ++i) {
        const PharaohNavalWalker *soldier = &c->walkers[legion->walkers[i]];
        if (soldier->action_state != WalkerActionCorpse && soldier->direction == ShipDirectionArrived)
            ++ready;
    }
    return ready == count ? formation_id : 0;
}

/* Complete C translation of Pharaoh.exe 0x004A4470. */
__declspec(noinline) void pharaoh_transport_legion_board(const PharaohTransportContext *c,
    int32_t formation_id)
{
    PharaohTransportFormation *legion = &c->formations[formation_id];
    legion->is_at_fort = 0;
    for (int32_t i = 0; i < FormationMaximumWalkers; ++i) {
        const int32_t id = legion->walkers[i];
        PharaohNavalWalker *soldier;
        if (id == 0)
            return;
        soldier = &c->walkers[id];
        if (soldier->action_state != WalkerActionCorpse) {
            soldier->alternative_location_index = 0;
            soldier->action_before_attack = soldier->action_state;
            soldier->action_state = SoldierActionOnShip;
            c->remove_route(c->user_data, id);
            c->detach_from_tile(c->user_data, id);
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004A44F0. */
__declspec(noinline) void pharaoh_transport_legion_land(const PharaohTransportContext *c,
    int32_t formation_id, int32_t x, int32_t y)
{
    const PharaohTransportFormation *legion = &c->formations[formation_id];
    for (int32_t i = 0; i < FormationMaximumWalkers; ++i) {
        const int32_t id = legion->walkers[i];
        PharaohNavalWalker *soldier;
        if (id == 0)
            return;
        soldier = &c->walkers[id];
        if (soldier->action_state != WalkerActionCorpse) {
            soldier->grid_offset = *c->grid_origin + y * PharaohShipGridStride + x;
            soldier->previous_x = soldier->x = (int16_t)x;
            soldier->previous_y = soldier->y = (int16_t)y;
            soldier->action_state = soldier->action_before_attack;
            soldier->cross_country_x = (int16_t)(soldier->x * CrossCountryScale);
            soldier->cross_country_y = (int16_t)(soldier->y * CrossCountryScale);
            c->attach_to_tile(c->user_data, id);
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004A46F0. */
void pharaoh_transport_sink(const PharaohTransportContext *c, int32_t walker_id)
{
    const PharaohNavalWalker *ship;
    c->wait_tick(c->user_data, walker_id);
    ship = &c->walkers[walker_id];
    if (ship->wait_ticks != TransportDrownTick)
        return;
    if (ship->troops_on_board) {
        PharaohTransportFormation *legion = &c->formations[ship->ship_formation_id];
        legion->ship_walker_id = 0;
        for (int32_t i = 0; i < FormationMaximumWalkers && legion->walkers[i] != 0; ++i)
            c->walkers[legion->walkers[i]].state = WalkerStateDead;
    }
    c->calculate_figures(c->user_data);
}

static void sail(const PharaohTransportContext *c, int32_t walker_id)
{
    c->move_ticks(c->user_data, walker_id, c->properties[c->walkers[walker_id].type].speed);
}

/* Complete C translation of Pharaoh.exe 0x004A4C40. */
void pharaoh_transport_sail_to_dock(const PharaohTransportContext *c, int32_t walker_id,
    int32_t *moving)
{
    PharaohNavalWalker *ship = &c->walkers[walker_id];
    sail(c, walker_id);
    if (ship->direction == ShipDirectionArrived) {
        ship->wait_ticks = 0;
        *moving = 0;
        if (c->dock_order_rank(c->user_data, ship->dock_building_id) >= 1 &&
            c->find_best_dock(c->user_data, walker_id) != ship->dock_building_id) {
            c->assign_dock(c->user_data, walker_id);
            return;
        }
        c->enqueue_for_building(c->user_data, walker_id, ship->dock_building_id);
        ship->action_state = TransportActionDocked;
    } else if (ship->direction == ShipDirectionReroute || ship->direction == ShipDirectionLost) {
        c->remove_route(c->user_data, walker_id);
    }
}

/* Complete C translation of Pharaoh.exe 0x004A4D00. */
void pharaoh_transport_sail_to_legion(const PharaohTransportContext *c, int32_t walker_id,
    int32_t *moving)
{
    PharaohNavalWalker *ship = &c->walkers[walker_id];
    sail(c, walker_id);
    if (ship->direction == ShipDirectionArrived) {
        int32_t formation_id;
        *moving = 0;
        formation_id = pharaoh_transport_legion_ready(c, walker_id);
        if (formation_id == 0)
            return;
        if (formation_id == ship->ship_formation_id) {
            PharaohTransportFormation *legion = &c->formations[formation_id];
            if (legion->ship_walker_id == 0) {
                ship->troops_on_board = 1;
                legion->order_x = ship->x;
                legion->order_y = ship->y;
                pharaoh_transport_legion_board(c, formation_id);
                ship->action_state = TransportActionSailing;
                legion->ship_walker_id = walker_id;
                ship->wait_ticks = 0;
                return;
            }
            ship->action_state = TransportActionGoingToLegion;
            ship->ship_formation_id = 0;
        }
        ship->wait_ticks = 0;
    } else if (ship->direction == ShipDirectionReroute) {
        c->remove_route(c->user_data, walker_id);
    } else if (ship->direction == ShipDirectionLost) {
        c->remove_route(c->user_data, walker_id);
        ship->action_state = TransportActionEvading;
    }
}

/* Complete C translation of Pharaoh.exe 0x004A4E10. The landing point starts
   as the native's reused slots (walker id, uninitialised local). */
void pharaoh_transport_sail_to_landing(const PharaohTransportContext *c, int32_t walker_id,
    int32_t *moving)
{
    PharaohNavalWalker *ship = &c->walkers[walker_id];
    int32_t formation_id;
    sail(c, walker_id);
    formation_id = ship->ship_formation_id;
    if (ship->direction == ShipDirectionArrived) {
        PharaohTransportFormation *legion;
        int32_t x = walker_id, y = 0;
        *moving = 0;
        if (ship->landing_x == 0 && ship->landing_y == 0)
            return;
        c->land_farthest_on_line(c->user_data, ship->landing_x, ship->landing_y,
            ship->x, ship->y, &x, &y);
        c->nearest_free_land(c->user_data, &x, &y);
        legion = &c->formations[formation_id];
        legion->order_x = (int16_t)x;
        legion->order_y = (int16_t)y;
        legion->x = (int16_t)x;
        legion->y = (int16_t)y;
        legion->ship_walker_id = 0;
        pharaoh_transport_legion_land(c, formation_id, x, y);
        ship->troops_on_board = 0;
        ship->ship_formation_id = 0;
        c->legion_move_to(c->user_data, ship->landing_x, ship->landing_y, formation_id, 0);
        ship->action_state = TransportActionSailing;
        ship->landing_x = 0;
        ship->landing_y = 0;
    } else if (ship->direction == ShipDirectionReroute) {
        c->remove_route(c->user_data, walker_id);
    } else if (ship->direction == ShipDirectionLost) {
        c->remove_route(c->user_data, walker_id);
        ship->action_state = TransportActionEvading;
    }
}

/* Complete C translation of Pharaoh.exe 0x004A4F60. */
void pharaoh_transport_docked(const PharaohTransportContext *c, int32_t walker_id)
{
    PharaohNavalWalker *ship = &c->walkers[walker_id];
    const PharaohNavalWalker *enemy;
    if (++ship->wait_ticks < TransportFaceEnemyWait)
        return;
    ship->wait_ticks = 0;
    enemy = &c->walkers[c->find_nearest_enemy(c->user_data, walker_id, NearestEnemyKind)];
    ship->previous_direction = (int8_t)c->target_direction(c->user_data, ship->x, ship->y,
        enemy->x, enemy->y);
}

/* Complete C translation of Pharaoh.exe 0x004AD450. */
void pharaoh_transport_enemy_move(const PharaohTransportContext *c, int32_t walker_id,
    int32_t *moving)
{
    PharaohNavalWalker *ship = &c->walkers[walker_id];
    sail(c, walker_id);
    if (ship->direction == ShipDirectionReroute)
        c->remove_route(c->user_data, walker_id);
    else if (ship->direction == ShipDirectionLost)
        ship->action_state = WalkerActionCorpse;
    else if (ship->direction == ShipDirectionArrived)
        *moving = 0;
}
