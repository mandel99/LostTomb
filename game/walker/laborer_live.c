#include "pharaoh/walker/laborer_live.h"
#include "pharaoh/runtime/format_unbounded.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,laborer_site_id)==0x5e && offsetof(PharaohWalkerQueryRecord,laborer_cycle)==0x6b &&
    offsetof(PharaohWalkerQueryRecord,slot_link_id)==0x3a && offsetof(PharaohWalkerQueryRecord,monument_to_building)==0x4e &&
    offsetof(PharaohWalkerQueryRecord,monument_to_position)==0x50 && offsetof(PharaohWalkerQueryRecord,destination_payload_074)==0x74 &&
    offsetof(PharaohWalkerQueryRecord,carrier_stock_index)==0x7a && offsetof(PharaohWalkerQueryRecord,pyramid_walk_mode)==0x120 &&
    offsetof(PharaohBuildingTypeRecord,pyramid_work_phase)==0x55 && offsetof(PharaohBuildingTypeRecord,royal_tomb_stock)==0x98 &&
    offsetof(PharaohBuildingTypeRecord,monument_remaining_blocks)==0xc8, "laborer fields");

enum { Corpse = 4, Fighting = 5, FerryGhost = 6, FerryWait = 7, Idle = 8, LeavingCamp = 9, GoingToFarm = 10,
    Retire = 11, Roaming = 12, ReturningHome = 13, Retire2 = 14, GoingToStorage = 15, AtStorage = 16,
    HaulingToPyramid = 17, WaitingForMason = 18, OnPyramidRamp = 19, TravellingOnPyramid = 20,
    CrossingToLevel = 21, WaitingOnLevel = 22, HaulingToSunTemple = 23, ReturningToSunTemple = 24,
    WorkingSunTemple = 25, HaulingToMausoleum = 26, ReturningToMausoleum = 27, WorkingMausoleum = 28,
    Resting = 29, WaitingForTeam = 30, HaulingToLibrary = 31, ReturningToLibrary = 32, WorkingLibrary = 33,
    HaulingToCaesareum = 34, HaulingToLighthouse = 35, HaulingToTomb = 36,
    LaborerFrames = 12, FightFrames = 0x20, CycleLength = 0x78, MaxRoam = 0x200, MaxCountryRoam = 0xc80,
    FerryWaitTicks = 100, TeamWaitStep = 30, TeamWaitLimit = 120, HaulRetargetTicks = 30, RestTicks = 42,
    StoragePauseTicks = 4, WorkSearchTries = 4, TeamSize = 5, LoadAmount = 400,
    RoyalTombGoods = 34, SledType = 0x56, SledPullerType = 0x60, MasonType = 0x51, BricklayerType = 0x50,
    MasonWaiting = 10, MasonReceiving = 11, BricklayerReceiving = 12, HaulingWaitPhase = 8,
    RampMode = 2, RampPhase = 8, RampDoneState = 19, WorkStep = 8,
    PyramidType = 0xb7, SunTempleType = 0xd5, MausoleumType = 0xde, LibraryType = 0xe1, CaesareumType = 0xe3,
    LighthouseType = 0xe4, SmallTombType = 0xe5, MediumTombType = 0xea, LargeTombType = 0xeb, GrandTombType = 0xec,
    ArrivedDirection = 8, BlockedDirection = 9, LostDirection = 10, PulledActionBefore = 17,
    RoamTerrainUsage = 1, WalkTerrainUsage = 3, SiteTerrainUsage = 7, HomeRoadRadius = 2,
    WalkerStateDead = 2, BuildingInUse = 1 };

static PharaohWalkerQueryRecord *laborer(const PharaohLaborerLive *c)
{
    return &c->walkers[*c->current_walker];
}

static int32_t tile_at(const PharaohLaborerLive *c, int32_t grid_offset)
{
    return c->building_grid[grid_offset];
}

/* The partner chain is valid while the leader still points back at this laborer and
   its destination tile still holds a building. */
static int32_t leader_tile(const PharaohLaborerLive *c, const PharaohWalkerQueryRecord *w, int32_t id)
{
    const PharaohWalkerQueryRecord *leader;
    if (w->leading_walker_id == 0) return 0;
    leader = &c->walkers[w->leading_walker_id];
    if (leader->leading_walker_id != id) return 0;
    return tile_at(c, leader->destination_grid_offset);
}

static void release_tomb(const PharaohLaborerLive *c, int32_t site)
{
    switch (c->buildings[site].building_type) {
    case SmallTombType: *c->small_tomb_busy = 0; break;
    case MediumTombType: *c->medium_tomb_busy = 0; break;
    case LargeTombType: *c->large_tomb_busy = 0; break;
    case GrandTombType: *c->grand_tomb_busy = 0; break;
    default: break;
    }
}

static void deliver_to_tomb(const PharaohLaborerLive *c, int32_t site)
{
    void *tomb;
    uint8_t *busy;
    switch (c->buildings[site].building_type) {
    case SmallTombType: tomb = c->small_tomb; busy = c->small_tomb_busy; break;
    case MediumTombType: tomb = c->medium_tomb; busy = c->medium_tomb_busy; break;
    case LargeTombType: tomb = c->large_tomb; busy = c->large_tomb_busy; break;
    case GrandTombType: tomb = c->grand_tomb; busy = c->grand_tomb_busy; break;
    default: return;
    }
    *busy = 0;
    c->buildings[site - c->buildings[site].subtype].royal_tomb_stock += LoadAmount;
    c->update_tomb_parts(c->user_data, tomb, site);
}

/* 0x0045B570 reports the part it could not take; a partial load is put back. */
static void withdraw_load(const PharaohLaborerLive *c, int32_t site)
{
    PharaohWalkerQueryRecord *w = laborer(c);
    int32_t missing;
    w->destination_payload_074 = 0;
    missing = c->storage_withdraw(c->user_data, *c->current_player, site, w->carrier_stock_index, LoadAmount);
    if (missing == LoadAmount) {
        laborer(c)->destination_payload_074 = 0;
    } else if (missing == 0) {
        laborer(c)->destination_payload_074 = LoadAmount;
    } else {
        c->storage_return(c->user_data, *c->current_player, site, laborer(c)->carrier_stock_index, LoadAmount - missing);
        laborer(c)->destination_payload_074 = 0;
    }
}

static void give_up_load(const PharaohLaborerLive *c, PharaohWalkerQueryRecord *w)
{
    w->resource_id = 0;
    w->action_state = Idle;
    c->detach_slot(c->user_data, *c->current_walker);
    laborer(c)->animation_frame = 0;
}

static void spawn_sled(const PharaohLaborerLive *c, int32_t player, int32_t leader, int clear_source)
{
    PharaohWalkerQueryRecord *w = laborer(c), *sled;
    int32_t id = c->create(c->user_data, player, SledType, w->x, w->y, 0);
    sled = &c->walkers[id];
    sled->action_state = Idle;
    sled->resource_id = laborer(c)->carrier_stock_index;
    sled->leading_walker_id = (int16_t)leader;
    sled->building_id = 0;
    sled->wait_ticks = 0;
    sled->roam_length = 0;
    if (clear_source) {
        sled->source_x = 0;
        sled->source_y = 0;
    }
}

/* Five pullers follow each other behind the laborer, alternating sides. */
static int32_t spawn_team(const PharaohLaborerLive *c, int32_t player)
{
    int32_t leader = *c->current_walker, side = 0, left;
    for (left = TeamSize; left; --left) {
        PharaohWalkerQueryRecord *w = laborer(c), *puller;
        int32_t id = c->create(c->user_data, player, SledPullerType, w->x, w->y, 0);
        puller = &c->walkers[id];
        puller->action_state = Idle;
        puller->leading_walker_id = (int16_t)leader;
        puller->building_id = 0;
        puller->wait_ticks = 0;
        puller->roam_length = 0;
        puller->resource_id = (uint8_t)side;
        side = 1 - side;
        leader = id;
    }
    return leader;
}

static void head_for_site(PharaohWalkerQueryRecord *w, const PharaohBuildingTypeRecord *site, uint8_t action)
{
    w->destination_x = site->road_access_x;
    w->action_state = action;
    w->destination_y = site->road_access_y;
    w->destination_grid_offset = site->grid_offset;
    w->roam_length = 0;
}

static void finish_team(const PharaohLaborerLive *c)
{
    laborer(c)->wait_ticks = 0;
    laborer(c)->animation_frame = 0;
}

static void load_pyramid_sled(const PharaohLaborerLive *c, int32_t id, int32_t tile, int32_t site)
{
    PharaohWalkerQueryRecord *w = laborer(c);
    int32_t player = c->buildings[tile].player, leader;
    uint8_t at_target = 0;
    w->action_state = WaitingForTeam;
    w->wait_ticks = 0;
    w->laborer_site_id = (int16_t)tile;
    c->set_layout_target(c->user_data, id, tile);
    w = laborer(c);
    if (w->x == w->destination_x && w->y == w->destination_y) {
        at_target = 1;
    } else {
        c->route_to_destination(c->user_data, *c->current_walker);
        w = laborer(c);
        if (w->slot_link_id <= 0) {
            c->storage_return(c->user_data, *c->current_player, site, w->carrier_stock_index, LoadAmount);
            laborer(c)->action_state = Idle;
            return;
        }
    }
    leader = spawn_team(c, player);
    spawn_sled(c, player, leader, 0);
    if (at_target) {
        laborer(c)->action_state = WaitingForMason;
        c->pair_with_mason(c->user_data, *c->current_walker);
        c->reset_travel(c->user_data, *c->current_walker);
    }
    finish_team(c);
}

static uint8_t site_still_active(const PharaohLaborerLive *c, int32_t tile)
{
    switch (c->buildings[tile].building_type) {
    case PyramidType: return c->pyramid_active(c->user_data, tile);
    case SunTempleType: return c->sun_temple_active(c->user_data, tile);
    case MausoleumType: return c->mausoleum_active(c->user_data, tile);
    case LibraryType: return c->library_active(c->user_data, tile);
    case CaesareumType: return c->caesareum_active(c->user_data, tile);
    case LighthouseType: return c->lighthouse_active(c->user_data, tile);
    default: return 1;
    }
}

static void laborer_at_storage(const PharaohLaborerLive *c, PharaohWalkerQueryRecord *w, int32_t id,
    const PharaohBuildingTypeRecord *home)
{
    int32_t tile, site;
    const PharaohBuildingTypeRecord *target;
    uint8_t action;
    w->is_ghost = 0;
    w->terrain_usage = WalkTerrainUsage;
    if (w->carrier_stock_index == RoyalTombGoods) {
        withdraw_load(c, w->laborer_site_id);
        w = laborer(c);
        if (w->destination_payload_074 == 0) {
            give_up_load(c, w);
            return;
        }
        c->detach_slot(c->user_data, *c->current_walker);
        w = laborer(c);
        target = &c->buildings[w->related_building_id_5c];
        w->action_state = HaulingToTomb;
        w->laborer_site_id = w->related_building_id_5c;
        w->destination_x = target->road_access_x;
        w->destination_y = target->road_access_y;
        w->destination_grid_offset = target->grid_offset;
        w->leading_walker_id = 0;
        w->wait_ticks = 0;
        w->roam_length = 0;
        spawn_sled(c, home->player, *c->current_walker, 1);
        laborer(c)->animation_frame = 0;
        return;
    }
    tile = leader_tile(c, w, id);
    if (tile == 0) {
        c->detach_slot(c->user_data, id);
        laborer(c)->state = WalkerStateDead;
        return;
    }
    if (!site_still_active(c, tile)) {
        c->detach_slot(c->user_data, *c->current_walker);
        laborer(c)->state = WalkerStateDead;
        return;
    }
    w = laborer(c);
    site = w->laborer_site_id;
    if (++w->wait_ticks <= StoragePauseTicks) {
        laborer(c)->animation_frame = 0;
        return;
    }
    withdraw_load(c, site);
    w = laborer(c);
    if (w->destination_payload_074 == 0) {
        give_up_load(c, w);
        return;
    }
    c->detach_slot(c->user_data, *c->current_walker);
    w = laborer(c);
    tile = tile_at(c, c->walkers[w->leading_walker_id].destination_grid_offset);
    target = &c->buildings[tile];
    switch (target->building_type) {
    case PyramidType: load_pyramid_sled(c, *c->current_walker, tile, site); return;
    case SunTempleType: action = HaulingToSunTemple; break;
    case CaesareumType: action = HaulingToCaesareum; break;
    case LighthouseType: action = HaulingToLighthouse; break;
    case LibraryType: action = HaulingToLibrary; break;
    case MausoleumType: action = HaulingToMausoleum; break;
    default:
        w->action_state = Idle;
        finish_team(c);
        return;
    }
    head_for_site(w, target, action);
    spawn_sled(c, target->player, spawn_team(c, target->player), 0);
    finish_team(c);
}

static void move_on_site(const PharaohLaborerLive *c, PharaohWalkerQueryRecord *w, int32_t speed)
{
    w->is_ghost = 0;
    w->terrain_usage = SiteTerrainUsage;
    c->move_ticks(c->user_data, *c->current_walker, speed);
}

/* Lost or blocked on the way: a blocked laborer drops its route, a lost one idles. */
static void haul_failed(const PharaohLaborerLive *c, PharaohWalkerQueryRecord *w)
{
    if (w->direction == BlockedDirection) {
        c->detach_slot(c->user_data, *c->current_walker);
        return;
    }
    if (w->direction == LostDirection) w->action_state = Idle;
}

static void hand_block_to_mason(PharaohWalkerQueryRecord *w, PharaohWalkerQueryRecord *mason)
{
    if (mason->type == MasonType && mason->action_state == MasonWaiting) {
        mason->action_state = MasonReceiving;
        mason->wait_ticks = 0;
    }
    w->action_state = Resting;
    w->wait_ticks = 0;
}

/* Every mode-th block reaches a waiting mason of the caesareum, lighthouse or library. */
static void hand_counted_block(const PharaohLaborerLive *c, PharaohWalkerQueryRecord *w, int32_t *pending, const int32_t *mode)
{
    PharaohWalkerQueryRecord *mason = &c->walkers[w->leading_walker_id];
    if (mason->type == MasonType && mason->action_state == MasonWaiting) {
        if (++*pending >= *mode) {
            *pending = 0;
            mason->action_state = MasonReceiving;
            mason->wait_ticks = 0;
        }
    }
    w->action_state = Resting;
    w->wait_ticks = 0;
}

static void haul_counted(const PharaohLaborerLive *c, PharaohWalkerQueryRecord *w, int32_t speed, int32_t *pending, const int32_t *mode)
{
    move_on_site(c, w, speed);
    w = laborer(c);
    if (w->direction == ArrivedDirection) hand_counted_block(c, w, pending, mode);
    else haul_failed(c, w);
}

/* Returning to a work site: arrival starts the work, blocked or lost laborers idle. */
static void return_to_work(const PharaohLaborerLive *c, PharaohWalkerQueryRecord *w, int32_t speed, uint8_t work)
{
    move_on_site(c, w, speed);
    w = laborer(c);
    if (w->direction == ArrivedDirection) {
        w->action_state = work;
        w->wait_ticks = 0;
    } else if (w->direction == BlockedDirection || w->direction == LostDirection) {
        w->action_state = Idle;
    }
}

typedef void (*LaborerWorkTick)(void *,int32_t,int32_t,int32_t);

static void work_site(const PharaohLaborerLive *c, PharaohWalkerQueryRecord *w, LaborerWorkTick work, LaborerWorkTick find)
{
    int32_t tile;
    w->is_ghost = 0;
    tile = tile_at(c, w->destination_grid_offset);
    if (tile == 0) {
        w->action_state = Idle;
        return;
    }
    work(c->user_data, tile, *c->current_walker, WorkStep);
    w = laborer(c);
    if (w->action_state != Idle) return;
    if (++w->transport_state_154 >= WorkSearchTries) {
        w->transport_state_154 = 0;
        return;
    }
    find(c->user_data, w->x, w->y, *c->current_walker);
}

static void haul_to_pyramid(const PharaohLaborerLive *c, PharaohWalkerQueryRecord *w, int32_t speed)
{
    int32_t tile, ignored_x, ignored_y;
    move_on_site(c, w, speed);
    w = laborer(c);
    if (++w->wait_ticks > HaulRetargetTicks) {
        w->wait_ticks = 0;
        tile = tile_at(c, w->destination_grid_offset);
        if (tile != 0 && c->buildings[tile].building_type == PyramidType && c->buildings[tile].pyramid_work_phase > 1 &&
            !c->level_tile(c->user_data, tile - c->buildings[tile].subtype, &ignored_x, &ignored_y, 1))
            laborer(c)->action_state = Idle;
    }
    w = laborer(c);
    if (w->direction == ArrivedDirection) {
        tile = tile_at(c, w->destination_grid_offset);
        if (tile == 0 || c->buildings[tile].building_type != PyramidType) {
            w->action_state = Idle;
        } else if (c->buildings[tile].pyramid_work_phase > 1) {
            laborer(c)->action_state = c->retarget(c->user_data, *c->current_walker) ? CrossingToLevel : Idle;
        } else {
            w->action_state = WaitingForMason;
            c->pair_with_mason(c->user_data, *c->current_walker);
            c->reset_travel(c->user_data, *c->current_walker);
        }
    } else if (w->direction == LostDirection) {
        w->state = WalkerStateDead;
    } else if (w->direction == BlockedDirection) {
        c->detach_slot(c->user_data, *c->current_walker);
    }
}

static void wait_for_team(const PharaohLaborerLive *c, int32_t speed)
{
    PharaohWalkerQueryRecord *w;
    if (!c->partner_working(c->user_data, *c->current_walker)) return;
    w = laborer(c);
    if (w->slot_link_id <= 0) {
        int16_t ticks = ++w->wait_ticks;
        if (ticks % TeamWaitStep == 0) {
            if (ticks >= TeamWaitLimit) w->action_state = Idle;
            else c->route_to_destination(c->user_data, *c->current_walker);
        }
    }
    if (!c->route_has_gap(c->user_data, *c->current_walker)) return;
    w = laborer(c);
    w->action_state = HaulingToPyramid;
    haul_to_pyramid(c, w, speed);
}

static void wait_for_mason(const PharaohLaborerLive *c, PharaohWalkerQueryRecord *w, int32_t id)
{
    int32_t tile, mason, level;
    w->is_ghost = 0;
    if (w->leading_walker_id != 0 &&
        (tile = tile_at(c, c->walkers[w->leading_walker_id].destination_grid_offset)) != 0 &&
        c->pyramid_active(c->user_data, tile)) {
        id = *c->current_walker;
    } else {
        id = *c->current_walker;
        level = laborer(c)->monument_to_building;
        mason = c->waiting_mason(c->user_data, level, 1);
        if (mason != 0) {
            id = *c->current_walker;
            c->walkers[id].leading_walker_id = (int16_t)mason;
            c->walkers[mason].leading_walker_id = (int16_t)id;
        } else {
            if (c->buildings[level].monument_remaining_blocks != 0) return;
            id = *c->current_walker;
            c->walkers[id].action_state = Idle;
            c->walkers[id].pyramid_walk_mode = 0;
        }
    }
    c->walk_on_ramp(c->user_data, id, RampMode, RampPhase, RampDoneState);
    w = laborer(c);
    if (w->action_state == Idle) w->pyramid_walk_mode = 0;
}

static void board_pyramid(const PharaohLaborerLive *c, PharaohWalkerQueryRecord *w, int32_t id)
{
    int32_t tile;
    w->is_ghost = 0;
    tile = tile_at(c, c->walkers[w->leading_walker_id].grid_offset);
    if (c->buildings[tile].building_type == PyramidType) {
        c->begin_travel(c->user_data, id, tile, w->monument_to_position, 0);
        laborer(c)->action_state = TravellingOnPyramid;
    } else {
        w->action_state = Idle;
        w->pyramid_walk_mode = 0;
    }
}

static void travel_on_pyramid(const PharaohLaborerLive *c, PharaohWalkerQueryRecord *w, int32_t id)
{
    w->is_ghost = 0;
    if (c->advance_travel(c->user_data, id, 1)) {
        int32_t partner = laborer(c)->leading_walker_id;
        PharaohWalkerQueryRecord *mason = &c->walkers[partner];
        if (mason->type == MasonType && mason->action_state == MasonWaiting) {
            mason->action_state = MasonReceiving;
            mason->wait_ticks = 0;
            c->deliver_block(c->user_data, partner);
        } else if (mason->type == BricklayerType && mason->action_state == MasonReceiving) {
            mason->action_state = BricklayerReceiving;
            mason->wait_ticks = 0;
            c->deliver_block(c->user_data, partner);
        }
        w = laborer(c);
        w->action_state = Resting;
        w->wait_ticks = 0;
        return;
    }
    haul_failed(c, laborer(c));
}

static void wait_on_level(const PharaohLaborerLive *c, int32_t id)
{
    PharaohWalkerQueryRecord *w;
    if (c->level_wait(c->user_data, id)) return;
    if (c->processing_blocked(c->user_data)) {
        laborer(c)->action_state = Idle;
        return;
    }
    w = laborer(c);
    if (++w->transport_state_154 >= WorkSearchTries) {
        w->action_state = Idle;
        return;
    }
    laborer(c)->action_state = c->retarget(c->user_data, *c->current_walker) ? CrossingToLevel : Idle;
}

static void haul_to_tomb(const PharaohLaborerLive *c, PharaohWalkerQueryRecord *w, int32_t speed)
{
    char text[0x1f4];
    w->terrain_usage = SiteTerrainUsage;
    c->move_ticks(c->user_data, *c->current_walker, speed);
    w = laborer(c);
    pharaoh_format_unbounded(text, "Laborer at x,y: %d, %d\n", w->x, w->y);
    c->output_debug(c->user_data, text);
    w = laborer(c);
    if (w->direction == ArrivedDirection) {
        deliver_to_tomb(c, w->laborer_site_id);
        laborer(c)->state = WalkerStateDead;
    } else if (w->direction == BlockedDirection) {
        c->detach_slot(c->user_data, *c->current_walker);
        w = laborer(c);
        w->state = WalkerStateDead;
        release_tomb(c, w->laborer_site_id);
    } else if (w->direction == LostDirection) {
        w->state = WalkerStateDead;
        release_tomb(c, w->laborer_site_id);
    }
}

static void go_to_storage(const PharaohLaborerLive *c, PharaohWalkerQueryRecord *w, int32_t id, int32_t speed)
{
    w->is_ghost = 0;
    w->use_cross_country = 0;
    w->terrain_usage = WalkTerrainUsage;
    if (leader_tile(c, w, id) == 0) {
        c->detach_slot(c->user_data, id);
        laborer(c)->state = WalkerStateDead;
        return;
    }
    c->move_ticks(c->user_data, id, speed);
    w = laborer(c);
    if (w->direction == ArrivedDirection) {
        w->action_state = AtStorage;
    } else if (w->direction == BlockedDirection) {
        c->detach_slot(c->user_data, *c->current_walker);
        w = laborer(c);
        w->state = WalkerStateDead;
        release_tomb(c, w->laborer_site_id);
    } else if (w->direction == LostDirection) {
        w->state = WalkerStateDead;
        release_tomb(c, w->laborer_site_id);
    }
}

static void leave_camp(const PharaohLaborerLive *c, PharaohWalkerQueryRecord *w, int32_t id, const PharaohBuildingTypeRecord *home)
{
    w->is_ghost = 1;
    w->transport_state_154 = 0;
    w->animation_frame = 0;
    w->laborer_cycle = 0;
    w->leading_walker_id = 0;
    if (--w->wait_ticks > 0) return;
    if (!c->road_within(c->user_data, home->x, home->y, home->size, HomeRoadRadius)) {
        laborer(c)->action_state = Corpse;
        return;
    }
    if (*c->pyramid_countdown >= 1) return;
    id = *c->current_walker;
    w = &c->walkers[id];
    w->action_state = LeavingCamp;
    w->destination_x = (int16_t)*c->result_x;
    w->destination_y = (int16_t)*c->result_y;
    c->cross_country_setup(c->user_data, id, w->cross_country_x, w->cross_country_y,
        w->destination_x * 15, w->destination_y * 15, 0);
    laborer(c)->roam_length = 0;
}

static void go_to_farm(const PharaohLaborerLive *c, PharaohWalkerQueryRecord *w, int32_t id, int32_t speed)
{
    if (c->buildings[w->laborer_site_id].state != BuildingInUse) {
        c->find_work(c->user_data, id);
        return;
    }
    w->terrain_usage = SiteTerrainUsage;
    w->is_ghost = 0;
    if (++w->roam_length >= MaxCountryRoam) w->state = WalkerStateDead;
    c->move_ticks(c->user_data, id, speed);
    w = laborer(c);
    if (w->direction == ArrivedDirection) c->arrive_at_farm(c->user_data, *c->current_walker);
    else if (w->direction == BlockedDirection) c->detach_slot(c->user_data, *c->current_walker);
    else if (w->direction == LostDirection) w->state = WalkerStateDead;
}

static void roam(const PharaohLaborerLive *c, PharaohWalkerQueryRecord *w, int32_t id, const PharaohBuildingTypeRecord *home)
{
    w->is_ghost = 0;
    if (++w->roam_length >= w->max_roam_length) {
        if (!c->road_within(c->user_data, home->x, home->y, home->size, HomeRoadRadius)) {
            id = *c->current_walker;
            c->walkers[id].state = WalkerStateDead;
            c->roam_ticks(c->user_data, id, 1);
            return;
        }
        id = *c->current_walker;
        w = &c->walkers[id];
        w->action_state = ReturningHome;
        w->destination_x = (int16_t)*c->result_x;
        w->destination_y = (int16_t)*c->result_y;
    }
    c->roam_ticks(c->user_data, id, 1);
}

void pharaoh_walker_laborer_action_live(const PharaohLaborerLive *c)
{
    int32_t id = *c->current_walker, speed, direction;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    const PharaohBuildingTypeRecord *home;
    w->terrain_usage = RoamTerrainUsage;
    w->use_cross_country = 0;
    w->max_roam_length = MaxRoam;
    speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    if (++w->animation_frame >= LaborerFrames) w->animation_frame = 0;
    if (++w->laborer_cycle >= CycleLength) w->laborer_cycle = 0;
    home = &c->buildings[w->building_id];
    if (home->state != BuildingInUse) {
        w->state = WalkerStateDead;
        return;
    }
    switch (w->action_state) {
    case Corpse:
        release_tomb(c, w->laborer_site_id);
        c->corpse_tick(c->user_data, id);
        break;
    case Fighting:
        c->melee(c->user_data, id);
        w = laborer(c);
        if (++w->animation_frame >= FightFrames) w->animation_frame = 0;
        break;
    case FerryGhost: w->image_id = 0; break;
    case FerryWait:
        w->animation_frame = 0;
        if (++w->wait_ticks > FerryWaitTicks) {
            w->wait_ticks = 0;
            if (!c->queued_for_ferry(c->user_data, id)) laborer(c)->action_state = Idle;
        }
        break;
    case Idle: leave_camp(c, w, id, home); break;
    case LeavingCamp:
        w->use_cross_country = 1;
        w->is_ghost = 1;
        if (c->cross_country_advance(c->user_data, id, 1) == 1) c->find_work(c->user_data, *c->current_walker);
        laborer(c)->is_ghost = 1;
        break;
    case GoingToFarm: go_to_farm(c, w, id, speed); break;
    case Retire: case Retire2: w->action_state = Idle; break;
    case Roaming: roam(c, w, id, home); break;
    case ReturningHome:
        c->move_ticks(c->user_data, id, speed);
        w = laborer(c);
        if (w->direction == ArrivedDirection || w->direction == BlockedDirection || w->direction == LostDirection)
            w->state = WalkerStateDead;
        break;
    case GoingToStorage: go_to_storage(c, w, id, speed); break;
    case AtStorage: laborer_at_storage(c, w, id, home); break;
    case HaulingToPyramid: haul_to_pyramid(c, w, speed); break;
    case WaitingForMason: wait_for_mason(c, w, id); break;
    case OnPyramidRamp: board_pyramid(c, w, id); break;
    case TravellingOnPyramid: travel_on_pyramid(c, w, id); break;
    case CrossingToLevel:
        w->use_cross_country = 1;
        w->is_ghost = 0;
        if (c->cross_country_advance(c->user_data, id, 1) == 1) {
            w = laborer(c);
            w->action_state = WaitingOnLevel;
            w->wait_ticks = 0;
        }
        break;
    case WaitingOnLevel: wait_on_level(c, id); break;
    case HaulingToSunTemple:
        move_on_site(c, w, speed);
        w = laborer(c);
        if (w->direction == ArrivedDirection) hand_block_to_mason(w, &c->walkers[w->leading_walker_id]);
        else haul_failed(c, w);
        break;
    case HaulingToMausoleum:
        move_on_site(c, w, speed);
        w = laborer(c);
        if (w->direction == ArrivedDirection) {
            hand_block_to_mason(w, &c->walkers[w->leading_walker_id]);
        } else if (w->direction == BlockedDirection) {
            c->detach_slot(c->user_data, *c->current_walker);
            laborer(c)->roam_length = 0;
        } else if (w->direction == LostDirection) {
            w->action_state = Idle;
        }
        break;
    case ReturningToSunTemple: return_to_work(c, w, speed, WorkingSunTemple); break;
    case WorkingSunTemple: work_site(c, w, c->sun_temple_work, c->sun_temple_find); break;
    case ReturningToMausoleum: return_to_work(c, w, speed, WorkingMausoleum); break;
    case WorkingMausoleum: work_site(c, w, c->mausoleum_work, c->mausoleum_find); break;
    case Resting:
        if (++w->wait_ticks > RestTicks) {
            w->action_state = Idle;
            w->pyramid_walk_mode = 0;
            w->wait_ticks = 0;
            w->is_ghost = 1;
        }
        break;
    case WaitingForTeam: wait_for_team(c, speed); break;
    case HaulingToLibrary: haul_counted(c, w, speed, c->library_pending, c->library_mode); break;
    case ReturningToLibrary:
        move_on_site(c, w, speed);
        w = laborer(c);
        if (w->direction == ArrivedDirection) {
            w->action_state = WorkingLibrary;
            w->wait_ticks = 0;
        } else {
            haul_failed(c, w);
        }
        break;
    case WorkingLibrary: work_site(c, w, c->library_work, c->library_find); break;
    case HaulingToCaesareum: haul_counted(c, w, speed, c->caesareum_pending, c->caesareum_mode); break;
    case HaulingToLighthouse: haul_counted(c, w, speed, c->lighthouse_pending, c->lighthouse_mode); break;
    case HaulingToTomb: haul_to_tomb(c, w, speed); break;
    default:
        w->action_state = Idle;
        break;
    }
    w = laborer(c);
    if (w->state == WalkerStateDead) --c->buildings[w->building_id].runtime_value_a6;
    direction = (int8_t)w->direction - *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) {
        direction += 8;
        *c->image_direction = direction;
    }
    switch (w->action_state) {
    case Corpse:
        w->image_id = *c->death_image + c->corpse_offsets[w->wait_ticks / 2];
        return;
    case FerryWait:
        w->image_id = (w->action_state_before_6_7 == PulledActionBefore ? *c->haul_image : *c->walk_image) +
            w->animation_frame * 8 + direction;
        return;
    case HaulingToPyramid: case WaitingForTeam:
        w->image_id = (w->leading_walker_id != 0 ? *c->haul_image : *c->walk_image) + w->animation_frame * 8 + direction;
        return;
    case OnPyramidRamp: case TravellingOnPyramid: case HaulingToSunTemple: case HaulingToMausoleum:
    case HaulingToLibrary: case HaulingToCaesareum: case HaulingToLighthouse: case HaulingToTomb:
        w->image_id = *c->haul_image + w->animation_frame * 8 + direction;
        return;
    case WaitingOnLevel: case WorkingSunTemple: case WorkingMausoleum: case WorkingLibrary:
        w->image_id = *c->work_image + (w->animation_frame >> 1) * 8 + direction;
        return;
    default:
        w->image_id = *c->walk_image + w->animation_frame * 8 + direction;
        return;
    }
}
