#include "pharaoh/walker/naval_walkers_live.h"
#include "pharaoh/scenario/player_record.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohBuildingTypeRecord,runtime_value_b4)==0xb4 && offsetof(PharaohWalkerQueryRecord,hit_points)==0x128 &&
    offsetof(PharaohWalkerQueryRecord,is_boat)==0x76, "transport ship fields");

enum { Sinking = 4, WaitAtBuilding = 8, ToDock = 9, Evading = 10, SailToDock = 11, SailToLegion = 12,
    SailToLanding = 13, Landing = 14, Anchored = 15, ToExit = 17, AtExit = 18, Relanding = 19, Docking = 20,
    ShipFrames = 12, DamagedPercent = 15, SinkFrames = 0x21, WreckFrames = 0x16,
    Arrived = 8, Blocked = 9, Lost = 10, BuildingInUse = 1 };

static PharaohWalkerQueryRecord *ship(const PharaohTransportShipLive *c)
{
    return &c->walkers[*c->current_walker];
}

/* The dock keeps the id of the ship lying on its water tile. */
static void mark_dock(const PharaohTransportShipLive *c, int32_t dock)
{
    PharaohBuildingTypeRecord *b = &c->buildings[dock];
    PharaohWalkerQueryRecord *w;
    c->water_tile_next_to(c->user_data, b->x, b->y, b->size);
    w = ship(c);
    b->runtime_value_b4 = (int16_t)(*c->result_x == w->x && *c->result_y == w->y ? *c->current_walker : 0);
}

static void ship_to_exit(const PharaohTransportShipLive *c, PharaohWalkerQueryRecord *w, int32_t speed)
{
    w->destination_x = *c->exit_point_x;
    w->destination_y = *c->exit_point_y;
    c->move_ticks(c->user_data, *c->current_walker, speed);
    w = ship(c);
    if (w->direction == Arrived) {
        w->action_state = AtExit;
        c->remove_route(c->user_data, *c->current_walker);
    } else if (w->direction == Blocked) {
        c->remove_route(c->user_data, *c->current_walker);
    } else if (w->direction == Lost) {
        w->action_state = Sinking;
    }
}

static void ship_image(const PharaohTransportShipLive *c, int32_t moving)
{
    PharaohWalkerQueryRecord *w = ship(c);
    int32_t direction = (int8_t)w->direction >= 8 ? (int8_t)w->previous_direction : (int8_t)w->direction, frame;
    direction -= *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) *c->image_direction = direction + 8;
    if (w->action_state == Sinking) {
        if (w->wait_ticks < SinkFrames) {
            int32_t swept = (uint8_t)c->sweep_has_passed(c->user_data, w->x, w->y);
            w = ship(c);
            w->image_id = (swept ? *c->swept_sink_image : *c->sink_image) + w->wait_ticks / 3 + *c->image_direction / 8;
        } else {
            frame = w->wait_ticks - SinkFrames;
            if (frame > WreckFrames) frame = WreckFrames;
            w->image_id = *c->wreck_image + frame;
        }
    } else if (moving) {
        int32_t swept = (uint8_t)c->sweep_has_passed(c->user_data, w->x, w->y);
        w = ship(c);
        w->image_id = (swept ? *c->swept_sail_image : *c->sail_image) + w->animation_frame / 3 * 8 + *c->image_direction;
    } else {
        int32_t swept = (uint8_t)c->sweep_has_passed(c->user_data, w->x, w->y);
        w = ship(c);
        w->image_id = (swept ? *c->swept_idle_image : *c->idle_image) + *c->image_direction;
    }
    if (*c->selected_transport == *c->current_walker && *c->selected_transport_active)
        w->cart_image_id = *c->marker_image + w->animation_frame * 8 / 12;
}

void pharaoh_walker_transport_ship_action_live(const PharaohTransportShipLive *c)
{
    int32_t moving = 1, speed, dock, percent, id;
    PharaohWalkerQueryRecord *w;
    c->flood_move_to_dry(c->user_data, c->flood_world, *c->current_walker);
    id = *c->current_walker;
    w = &c->walkers[id];
    speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    dock = w->building_id;
    if (dock) {
        mark_dock(c, dock);
        w = ship(c);
    }
    w->is_ghost = 0;
    w->is_boat = 1;
    w->cart_image_id = 0;
    if (++w->animation_frame >= ShipFrames) w->animation_frame = 0;
    if (c->buildings[dock].state != BuildingInUse) w->action_state = Sinking;
    if (w->hit_points <= 0) w->action_state = Sinking;
    percent = c->scale_to_percent(c->user_data, w->hit_points, w->maximum_hit_points);
    w = ship(c);
    if (w->action_state != SailToDock && w->action_state != Anchored && w->action_state != Sinking &&
        percent <= DamagedPercent && percent > 0)
        c->assign_dock(c->user_data, *c->current_walker);
    w = ship(c);
    id = *c->current_walker;
    switch (w->action_state) {
    case Sinking: c->sink(c->user_data, id); break;
    case WaitAtBuilding: c->wait_at_building(c->user_data, id, dock, &moving); break;
    case ToDock: c->move_to_dock(c->user_data, id, &moving); break;
    case Evading: c->evade(c->user_data, id, &moving); break;
    case SailToDock: c->sail_to_dock(c->user_data, id, &moving); break;
    case SailToLegion: c->sail_to_legion(c->user_data, id, &moving); break;
    case SailToLanding: c->sail_to_landing(c->user_data, id, &moving); break;
    case Landing: case Relanding:
        w->is_ghost = 0;
        w->wait_ticks = 0;
        c->sail_to_landing(c->user_data, id, &moving);
        break;
    case Anchored: moving = 0; break;
    case ToExit: ship_to_exit(c, w, speed); break;
    case AtExit: w->is_ghost = 1; break;
    case Docking:
        c->move_to_dock(c->user_data, id, &moving);
        c->docked(c->user_data, *c->current_walker);
        break;
    default: w->action_state = Sinking; break;
    }
    ship_image(c, moving);
}

enum { WarshipWaitAtWharf = 8, WarshipToAttack = 9, WarshipPatrol = 10, WarshipSail = 11, WarshipEvade = 12,
    WarshipToDock = 13, WarshipAnchored = 15, WarshipLeaving = 17, WarshipGone = 18, WarshipReturning = 19,
    WarshipSailAndFace = 20, WarshipPatrolAlt = 23, WarshipAttack = 24, WarshipDamagedPercent = 15,
    WarshipHolding = 2 };
_Static_assert(offsetof(PharaohWalkerQueryRecord,request_event_id)==0x132 && offsetof(PharaohWalkerQueryRecord,transport_state_154)==0x154,
    "warship fields");

static PharaohWalkerQueryRecord *warship(const PharaohWarshipLive *c)
{
    return &c->walkers[*c->current_walker];
}

static void warship_sink(PharaohWalkerQueryRecord *w)
{
    if (w->action_state != Sinking) w->wait_ticks = -1;
    w->action_state = Sinking;
}

static void warship_route_end(const PharaohWarshipLive *c, PharaohWalkerQueryRecord *w)
{
    if (w->direction == Blocked) c->remove_route(c->user_data, *c->current_walker);
    else if (w->direction == Lost) warship_sink(w);
}

static void warship_image(const PharaohWarshipLive *c, int32_t moving)
{
    PharaohWalkerQueryRecord *w;
    int32_t direction, frame;
    c->refresh_route(c->user_data, *c->current_walker);
    w = warship(c);
    direction = (int8_t)w->direction >= 8 ? (int8_t)w->previous_direction : (int8_t)w->direction;
    direction -= *c->orientation;
    if (direction < 0) direction += 8;
    if (w->action_state == Sinking) {
        if (w->wait_ticks < SinkFrames) {
            w->image_id = *c->sink_image + w->wait_ticks / 3 + direction / 8;
        } else {
            frame = w->wait_ticks - SinkFrames;
            if (frame > WreckFrames) frame = WreckFrames;
            w->image_id = *c->wreck_image + frame;
        }
    } else if (moving && w->transport_state_154 != WarshipHolding) {
        w->image_id = *c->sail_image + w->animation_frame / 3 * 8 + direction;
    } else {
        w->image_id = *c->idle_image + direction;
    }
    if (*c->selected_warship == *c->current_walker && *c->selected_warship_active)
        w->cart_image_id = *c->marker_image + w->animation_frame * 8 / 12;
}

void pharaoh_walker_warship_action_live(const PharaohWarshipLive *c)
{
    int32_t moving = 1, speed, dock, percent, id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    PharaohBuildingTypeRecord *b;
    PharaohScenarioPlayerRuntime *player;
    if (w->request_event_id >= 0) {
        if (w->action_state == WarshipGone) {
            w->is_ghost = 1;
            return;
        }
        if (w->action_state != WarshipLeaving) {
            c->remove_route(c->user_data, id);
            w = warship(c);
            w->roam_length = 0;
            w->progress_on_tile = 0;
            w->action_state = WarshipLeaving;
        }
    }
    speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    player = (PharaohScenarioPlayerRuntime *)(void *)c->players + *c->current_player;
    player->soldiers += 1;
    dock = w->building_id;
    if (dock) {
        b = &c->buildings[dock];
        c->water_tile_next_to(c->user_data, b->x, b->y, b->size);
        w = warship(c);
        b->runtime_value_b4 = (int16_t)(*c->result_x == w->x && *c->result_y == w->y ? *c->current_walker : 0);
    }
    w->is_ghost = 0;
    w->is_boat = 1;
    w->cart_image_id = 0;
    if (++w->animation_frame >= ShipFrames) w->animation_frame = 0;
    if (c->buildings[dock].state != BuildingInUse) warship_sink(w);
    if (w->hit_points <= 0) warship_sink(w);
    percent = c->scale_to_percent(c->user_data, w->hit_points, w->maximum_hit_points);
    w = warship(c);
    if (w->action_state != WarshipToDock && w->action_state != WarshipAnchored && w->action_state != Sinking &&
        percent <= WarshipDamagedPercent && percent > 0)
        c->assign_dock(c->user_data, *c->current_walker);
    w = warship(c);
    id = *c->current_walker;
    switch (w->action_state) {
    case Sinking: c->sink(c->user_data, id); break;
    case WarshipWaitAtWharf:
        c->wait_at_wharf(c->user_data, id, &moving);
        c->fire_at_enemy(c->user_data, *c->current_walker);
        break;
    case WarshipToAttack: c->move_to_attack(c->user_data, id, &moving); break;
    case WarshipPatrol: case WarshipPatrolAlt: c->patrol(c->user_data, id, &moving); break;
    case WarshipSail:
        c->sail_to_destination(c->user_data, id, &moving);
        c->fire_at_enemy(c->user_data, *c->current_walker);
        break;
    case WarshipEvade:
        c->evade(c->user_data, id, &moving);
        c->fire_at_enemy(c->user_data, *c->current_walker);
        break;
    case WarshipToDock: c->return_to_dock(c->user_data, id, &moving); break;
    case WarshipAnchored: moving = 0; break;
    case WarshipLeaving:
        w->destination_x = *c->exit_point_x;
        w->destination_y = *c->exit_point_y;
        c->move_ticks(c->user_data, id, speed);
        w = warship(c);
        if (w->direction == Arrived) {
            w->action_state = WarshipGone;
            c->remove_route(c->user_data, *c->current_walker);
        } else {
            warship_route_end(c, w);
        }
        break;
    case WarshipGone: w->is_ghost = 1; break;
    case WarshipReturning:
        w->is_ghost = 0;
        w->wait_ticks = 0;
        c->move_ticks(c->user_data, id, speed);
        if (warship(c)->direction != Arrived) break;
        c->move_ticks(c->user_data, *c->current_walker, speed);
        w = warship(c);
        if (w->direction == Arrived) w->action_state = WarshipWaitAtWharf;
        else warship_route_end(c, w);
        break;
    case WarshipSailAndFace:
        c->sail_to_destination(c->user_data, id, &moving);
        c->fire_at_enemy(c->user_data, *c->current_walker);
        c->face_enemy(c->user_data, *c->current_walker);
        break;
    case WarshipAttack: c->attack_ship(c->user_data, id, &moving); break;
    default: warship_sink(w); break;
    }
    warship_image(c, moving);
}

enum { FerryIdle = 8, FerryToFar = 9, FerryToHome = 10, FerryLoading = 11, FerryUnloadHome = 12,
    FerryLoadingFar = 13, FerryUnloadFar = 14, FerryCapacity = 4, FerryPatience = 100,
    DockAbandoned = 2, WalkerStateDead = 2 };
_Static_assert(offsetof(PharaohWalkerQueryRecord,ferry_path_id)==0x11c && offsetof(PharaohBuildingTypeRecord,linked_ferry_building_id)==0xc4 &&
    offsetof(PharaohBuildingTypeRecord,runtime_value_ca)==0xca && offsetof(PharaohBuildingTypeRecord,num_workers)==0x40 &&
    offsetof(PharaohWalkerQueryRecord,source_x)==0x2c, "ferry fields");

static PharaohWalkerQueryRecord *ferry(const PharaohFerryLive *c)
{
    return &c->walkers[*c->current_walker];
}

static int32_t ferry_load_count(const PharaohFerryLive *c, const PharaohFerryQueueRecord *q)
{
    return c->queue_size(c->user_data, q) < FerryCapacity ? c->queue_size(c->user_data, q) : FerryCapacity;
}

static void ferry_sink(const PharaohFerryLive *c, PharaohWalkerQueryRecord *w, int32_t action, int32_t path)
{
    if (action != Sinking) w->wait_ticks = -1;
    w->action_state = Sinking;
    c->paths[path].active = 0;
}

static int32_t docks_abandoned(const PharaohBuildingTypeRecord *a, const PharaohBuildingTypeRecord *b)
{
    return a->state == DockAbandoned && b->state == DockAbandoned;
}

static void ferry_after_crossing(PharaohWalkerQueryRecord *w, int32_t arrived_action)
{
    if (w->direction == Arrived) w->action_state = (uint8_t)arrived_action;
    else if (w->direction == Blocked || w->direction == Lost) w->action_state = FerryIdle;
}

static void ferry_load_home(const PharaohFerryLive *c, PharaohWalkerQueryRecord *w, int32_t home_id, int32_t far_id,
    const PharaohBuildingTypeRecord *far, int32_t home_queue, int32_t leader)
{
    const PharaohFerryQueueRecord *q = &c->ferry_queues[home_queue];
    int32_t board;
    board = c->walkers[leader].action_state == FerryToFar;
    if (c->queue_size(c->user_data, q) != 0) {
        w = ferry(c);
        if (++w->wait_ticks > FerryPatience || c->queue_size(c->user_data, q) >= FerryCapacity) board = 1;
    }
    if (!board) return;
    c->board_passengers(c->user_data, *c->current_walker, home_id, ferry_load_count(c, q));
    w = ferry(c);
    w->criminal_target_id = (int16_t)far_id;
    c->water_tile_next_to(c->user_data, far->x, far->y, far->size);
    w = ferry(c);
    w->destination_x = (int16_t)*c->result_x;
    w->destination_y = (int16_t)*c->result_y;
    w->source_x = w->x;
    w->source_y = w->y;
    w->action_state = FerryToFar;
    w->wait_ticks = 0;
}

static void ferry_image(const PharaohFerryLive *c, int32_t path)
{
    PharaohWalkerQueryRecord *w = ferry(c);
    int32_t direction = (int8_t)w->direction >= 8 ? (int8_t)w->previous_direction : (int8_t)w->direction;
    int32_t i, frame, swept;
    direction -= *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) *c->image_direction = direction + 8;
    if (w->action_state == Sinking) {
        int32_t *child = c->paths[path].child_walker_ids;
        w->state = WalkerStateDead;
        c->corpse_tick(c->user_data, *c->current_walker);
        for (i = 0; i < c->passenger_count(c->user_data, *c->current_walker); ++i, ++child) {
            if (*child > 0) {
                int32_t passenger = *child;
                *child = -1;
                c->corpse_tick(c->user_data, passenger);
            }
        }
    }
    w = ferry(c);
    if (w->action_state == Sinking) {
        if (w->wait_ticks < SinkFrames) {
            swept = (uint8_t)c->sweep_has_passed(c->user_data, w->x, w->y);
            w = ferry(c);
            w->image_id = (swept ? *c->swept_sink_image : *c->sink_image) + w->wait_ticks / 3 + *c->image_direction / 8;
        } else {
            frame = w->wait_ticks - SinkFrames;
            if (frame > WreckFrames) frame = WreckFrames;
            w->image_id = *c->wreck_image + frame;
        }
    } else if (w->action_state > FerryIdle && w->action_state <= FerryToHome) {
        swept = (uint8_t)c->sweep_has_passed(c->user_data, w->x, w->y);
        w = ferry(c);
        w->image_id = (swept ? *c->swept_sail_image : *c->sail_image) + w->animation_frame / 3 * 8 + *c->image_direction;
    } else {
        swept = (uint8_t)c->sweep_has_passed(c->user_data, w->x, w->y);
        ferry(c)->image_id = (swept ? *c->swept_idle_image : *c->idle_image) + *c->image_direction;
    }
}

void pharaoh_walker_ferry_action_live(const PharaohFerryLive *c)
{
    PharaohWalkerQueryRecord *w = ferry(c);
    int32_t home_id, far_id, home_queue, far_queue, leader, wait_limit, path, action;
    const PharaohBuildingTypeRecord *home, *far;
    w->is_boat = 1;
    home_id = w->building_id;
    home = &c->buildings[home_id];
    far_id = home->linked_ferry_building_id;
    home_queue = home->runtime_value_ca;
    far = &c->buildings[far_id];
    leader = far->walker_id;
    far_queue = far->runtime_value_ca;
    wait_limit = (100 - c->scale_to_percent(c->user_data, home->num_workers,
        c->labor_models[home->building_type * 10])) / 10;
    w = ferry(c);
    path = w->ferry_path_id;
    if (++w->animation_frame >= ShipFrames) w->animation_frame = 0;
    action = w->action_state;
    switch (action) {
    case Sinking: w->state = WalkerStateDead; break;
    case FerryIdle:
        w->action_state = c->passenger_count(c->user_data, *c->current_walker) > 0 ? FerryToFar : FerryToHome;
        w = ferry(c);
        if (docks_abandoned(home, far) || home->num_workers == 0 || far->num_workers == 0)
            ferry_sink(c, w, w->action_state, path);
        break;
    case FerryToFar:
        c->wait_schedule(c->user_data, *c->current_walker, wait_limit);
        if (docks_abandoned(home, far)) ferry_sink(c, ferry(c), ferry(c)->action_state, path);
        else ferry_after_crossing(ferry(c), FerryUnloadFar);
        break;
    case FerryToHome:
        c->wait_schedule(c->user_data, *c->current_walker, wait_limit);
        if (docks_abandoned(home, far)) ferry_sink(c, ferry(c), ferry(c)->action_state, path);
        else ferry_after_crossing(ferry(c), FerryUnloadHome);
        break;
    case FerryLoading:
        if (far_id <= 0 || home->state == DockAbandoned || far->state == DockAbandoned ||
            home->num_workers == 0 || far->num_workers == 0)
            ferry_sink(c, w, action, path);
        else
            ferry_load_home(c, w, home_id, far_id, far, home_queue, leader);
        break;
    case FerryUnloadHome:
        c->unload(c->user_data, *c->current_walker, home_id);
        ferry(c)->action_state = FerryLoading;
        break;
    case FerryLoadingFar: {
        const PharaohFerryQueueRecord *q = &c->ferry_queues[far_queue];
        if (c->queue_size(c->user_data, q) != 0)
            c->board_passengers(c->user_data, *c->current_walker, far_id, ferry_load_count(c, q));
        w = ferry(c);
        w->criminal_target_id = w->building_id;
        w->action_state = FerryToHome;
        w->wait_ticks = 0;
        w->destination_x = w->source_x;
        w->destination_y = w->source_y;
        break;
    }
    case FerryUnloadFar:
        c->unload(c->user_data, *c->current_walker, far_id);
        ferry(c)->action_state = FerryLoadingFar;
        break;
    default: break;
    }
    ferry_image(c, path);
}
