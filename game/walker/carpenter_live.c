#include "pharaoh/walker/carpenter_live.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohBuildingTypeRecord,runtime_value_a6)==0xa6 && offsetof(PharaohWalkerQueryRecord,transport_state_154)==0x154 &&
    offsetof(PharaohWalkerQueryRecord,destination_grid_offset)==0x28, "carpenter fields");

enum { Corpse = 4, Fighting = 5, FerryGhost = 6, FerryWait = 7, Roaming = 8, GoingToSite = 9, Working = 10,
    HeadingHome = 11, OnRamp = 12, BackToRoute = 13, CarpenterFrames = 12, MaxRoam = 0x200, GhostTicks = 10,
    TaskWaitBase = 30, TaskWaitSpread = 30, FerryWaitTicks = 100, WorkPhase = 11, MausoleumPhase = 8,
    MausoleumRest = 10, AbuSimbelRetries = 4, RampMode = 1, RampPhase = 10,
    GuildType = 0xb1, PyramidType = 0xb7, ObeliskType = 0xcf, ObeliskType2 = 0xd0, SphinxType = 0xd2,
    SunTempleType = 0xd5, MausoleumType = 0xde, LibraryType = 0xe1, CaesareumType = 0xe3,
    LighthouseType = 0xe4, AbuSimbelType = 0xe6,
    RoamTerrainUsage = 1, WalkTerrainUsage = 3, SiteTerrainUsage = 7, HomeRoadRadius = 2,
    Arrived = 8, Blocked = 9, Lost = 10, WalkerStateDead = 2, BuildingInUse = 1 };

static PharaohWalkerQueryRecord *carpenter(const PharaohCarpenterLive *c)
{
    return &c->walkers[*c->current_walker];
}

static int16_t tile_type(const PharaohCarpenterLive *c, int32_t tile)
{
    return c->buildings[tile].building_type;
}

/* The guild counts its carpenters in +0xA6. */
static void leave_guild(const PharaohCarpenterLive *c, int32_t guild)
{
    --c->buildings[guild].runtime_value_a6;
}

static void carpenter_roam(const PharaohCarpenterLive *c, PharaohWalkerQueryRecord *w)
{
    const PharaohBuildingTypeRecord *home;
    if (++w->roam_length < w->max_roam_length) {
        c->roam_ticks(c->user_data, *c->current_walker, 1);
        return;
    }
    home = &c->buildings[w->building_id];
    if (!c->road_within(c->user_data, home->x, home->y, home->size, HomeRoadRadius)) {
        carpenter(c)->action_state = Corpse;
        c->roam_ticks(c->user_data, *c->current_walker, 1);
        return;
    }
    w = carpenter(c);
    w->action_state = BackToRoute;
    w->destination_x = (int16_t)*c->result_x;
    w->destination_y = (int16_t)*c->result_y;
    c->remove_route(c->user_data, *c->current_walker);
    carpenter(c)->roam_length = 0;
    c->roam_ticks(c->user_data, *c->current_walker, 1);
}

static void carpenter_look_for_job(const PharaohCarpenterLive *c, PharaohWalkerQueryRecord *w)
{
    if (w->is_ghost) {
        if (++w->wait_ticks > GhostTicks) w->is_ghost = 0;
        return;
    }
    ++w->wait_ticks;
    pharaoh_random_generator_advance(&c->random);
    if (w->wait_ticks > (int32_t)(c->random.values->random_1_15_bit % TaskWaitSpread) + TaskWaitBase) {
        if (c->find_job(c->user_data, w->x, w->y, *c->current_walker)) {
            carpenter(c)->action_state = GoingToSite;
            c->remove_route(c->user_data, *c->current_walker);
            carpenter(c)->roam_length = 0;
        }
        w = carpenter(c);
        w->wait_ticks = 0;
    }
    if (w->action_state == Roaming) carpenter_roam(c, w);
    else w->animation_frame = 0;
}

static int32_t is_walk_site(int16_t type)
{
    return type == SunTempleType || type == CaesareumType || type == LibraryType || type == LighthouseType ||
        type == MausoleumType;
}

static int32_t is_work_site(int16_t type)
{
    return type == SphinxType || type == ObeliskType || type == ObeliskType2 || is_walk_site(type) ||
        type == AbuSimbelType;
}

static void carpenter_go_to_site(const PharaohCarpenterLive *c, PharaohWalkerQueryRecord *w, int32_t speed)
{
    int32_t tile = c->building_grid[w->destination_grid_offset];
    w->is_ghost = 0;
    w->terrain_usage = WalkTerrainUsage;
    if (tile && is_walk_site(tile_type(c, tile))) w->terrain_usage = SiteTerrainUsage;
    c->move_ticks(c->user_data, *c->current_walker, speed);
    w = carpenter(c);
    if (w->direction == Arrived) {
        if (tile && tile_type(c, tile) == PyramidType) {
            w->action_state = OnRamp;
            c->reset_travel(c->user_data, *c->current_walker);
        } else if (tile && is_work_site(tile_type(c, tile))) {
            w->action_state = Working;
            w->wait_ticks = 0;
        } else {
            w->action_state = HeadingHome;
        }
    } else if (w->direction == Lost) {
        w->action_state = Roaming;
        w->wait_ticks = 0;
    } else if (w->direction == Blocked) {
        c->remove_route(c->user_data, *c->current_walker);
    }
}

static void carpenter_work(const PharaohCarpenterLive *c, PharaohWalkerQueryRecord *w)
{
    int32_t tile = c->building_grid[w->destination_grid_offset], id = *c->current_walker;
    const PharaohBuildingTypeRecord *home;
    w->is_ghost = 0;
    if (tile == 0) {
        w->action_state = Roaming;
        w->wait_ticks = 0;
        return;
    }
    home = &c->buildings[w->building_id];
    if (home->state != BuildingInUse) {
        w->state = WalkerStateDead;
        return;
    }
    switch (tile_type(c, tile)) {
    case PyramidType: c->pyramid_work(c->user_data, tile, id); break;
    case SphinxType: c->sphinx_work(c->user_data, tile, id, WorkPhase); break;
    case ObeliskType: case ObeliskType2: c->obelisk_work(c->user_data, tile, id, WorkPhase); break;
    case SunTempleType: c->sun_temple_work(c->user_data, tile, id, WorkPhase); break;
    case CaesareumType: c->caesareum_work(c->user_data, c->caesareum, tile, id, WorkPhase); break;
    case LighthouseType: c->lighthouse_work(c->user_data, c->lighthouse, tile, id, WorkPhase); break;
    case LibraryType: c->library_work(c->user_data, c->library, tile, id, WorkPhase); break;
    case AbuSimbelType:
        c->abu_simbel_work(c->user_data, c->abu_simbel, tile, id, WorkPhase);
        w = carpenter(c);
        if (w->action_state != HeadingHome) break;
        if (++w->transport_state_154 >= AbuSimbelRetries) {
            w->transport_state_154 = 0;
            break;
        }
        c->abu_simbel_find(c->user_data, c->abu_simbel, w->x, w->y, *c->current_walker, 1);
        break;
    case MausoleumType:
        c->mausoleum_work(c->user_data, tile, id, MausoleumPhase);
        w = carpenter(c);
        if (w->action_state == Roaming) w->wait_ticks = MausoleumRest;
        break;
    default:
        w->action_state = HeadingHome;
        w->destination_x = home->road_access_x;
        w->destination_y = home->road_access_y;
        break;
    }
}

static void carpenter_walk_back(const PharaohCarpenterLive *c, PharaohWalkerQueryRecord *w, int32_t speed, int32_t rejoin)
{
    w->is_ghost = 0;
    w->terrain_usage = SiteTerrainUsage;
    c->move_ticks(c->user_data, *c->current_walker, speed);
    w = carpenter(c);
    if (rejoin && w->direction == Arrived) {
        w->action_state = Roaming;
        w->wait_ticks = 0;
        w->is_ghost = 1;
        return;
    }
    if (w->direction != Arrived && w->direction != Lost && w->direction != Blocked) return;
    if (w->direction == Blocked) {
        c->remove_route(c->user_data, *c->current_walker);
        w = carpenter(c);
    }
    w->state = WalkerStateDead;
    leave_guild(c, w->building_id);
}

void pharaoh_walker_carpenter_action_live(const PharaohCarpenterLive *c)
{
    int32_t id = *c->current_walker, speed, direction;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    PharaohBuildingTypeRecord *home;
    if (++w->animation_frame >= CarpenterFrames) w->animation_frame = 0;
    w->terrain_usage = RoamTerrainUsage;
    w->use_cross_country = 0;
    w->max_roam_length = MaxRoam;
    speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    home = &c->buildings[w->building_id];
    if (home->state != BuildingInUse || home->building_type != GuildType) {
        w->state = WalkerStateDead;
        return;
    }
    switch (w->action_state) {
    case Corpse:
        c->corpse_tick(c->user_data, id);
        w = carpenter(c);
        if (w->state == WalkerStateDead) leave_guild(c, w->building_id);
        break;
    case Fighting:
        w->is_ghost = 0;
        c->melee(c->user_data, id);
        break;
    case FerryGhost: w->image_id = 0; break;
    case FerryWait:
        w->animation_frame = 0;
        if (++w->wait_ticks > FerryWaitTicks) {
            w->wait_ticks = 0;
            if (!(uint8_t)c->queued_for_ferry(c->user_data, id)) carpenter(c)->action_state = Roaming;
        }
        break;
    case Roaming: carpenter_look_for_job(c, w); break;
    case GoingToSite: carpenter_go_to_site(c, w, speed); break;
    case Working: carpenter_work(c, w); break;
    case HeadingHome: carpenter_walk_back(c, w, speed, 0); break;
    case BackToRoute: carpenter_walk_back(c, w, speed, 1); break;
    case OnRamp:
        w->is_ghost = 0;
        c->walk_on_ramp(c->user_data, id, RampMode, WorkPhase, RampPhase);
        break;
    default: break;
    }
    w = carpenter(c);
    direction = (int8_t)w->direction - *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) {
        direction += 8;
        *c->image_direction = direction;
    }
    if (w->action_state == Corpse)
        w->image_id = *c->death_image + c->corpse_offsets[w->wait_ticks / 2];
    else if (w->action_state == Working)
        w->image_id = *c->work_image + (w->animation_frame >> 1) * 8 + direction;
    else
        w->image_id = *c->walk_image + w->animation_frame * 8 + direction;
}

/* Complete C translation of Pharaoh.exe 0x004A7EA0 (walker type 80). States:
   4 corpse, 5 fighting, 6 ferry ghost, 7 ferry wait, 8 roaming, 9 heading
   home, 10 going to the site, 11 waiting at the pyramid, 12 working,
   13 onto the ramp, 14 choosing a piece, 15 travelling with it. */
enum { BrickRoaming = 8, BrickHome = 9, BrickGoing = 10, BrickWaiting = 11, BrickWorking = 12,
    BrickRamp = 13, BrickPiece = 14, BrickTravel = 15, BrickGuildType = 0xb2, BrickFrames = 12,
    BrickPhase = 9, PyramidTerrain = 0x10000000 };

static PharaohWalkerQueryRecord *bricklayer(const PharaohBricklayerLive *c)
{
    return &c->walkers[*c->current_walker];
}

static void bricklayer_dies(const PharaohBricklayerLive *c, PharaohWalkerQueryRecord *w)
{
    w->state = WalkerStateDead;
    --c->buildings[w->building_id].runtime_value_a6;
}

static void bricklayer_look_for_job(const PharaohBricklayerLive *c, PharaohWalkerQueryRecord *w,
    const PharaohBuildingTypeRecord *home)
{
    ++w->wait_ticks;
    pharaoh_random_generator_advance(&c->random);
    if (w->wait_ticks > (int32_t)(c->random.values->random_1_15_bit % TaskWaitSpread) + TaskWaitBase) {
        if (c->find_job(c->user_data, w->x, w->y, *c->current_walker)) {
            bricklayer(c)->action_state = BrickGoing;
            c->remove_route(c->user_data, *c->current_walker);
            bricklayer(c)->roam_length = 0;
        }
        w = bricklayer(c);
        w->wait_ticks = 0;
    }
    if (w->action_state != BrickRoaming) {
        w->animation_frame = 0;
        return;
    }
    if (++w->roam_length >= w->max_roam_length) {
        if (!c->road_within(c->user_data, home->x, home->y, home->size, HomeRoadRadius)) {
            bricklayer(c)->action_state = Corpse;
            c->roam_ticks(c->user_data, *c->current_walker, 1);
            return;
        }
        w = bricklayer(c);
        w->action_state = BrickHome;
        w->destination_x = (int16_t)*c->result_x;
        w->destination_y = (int16_t)*c->result_y;
        c->remove_route(c->user_data, *c->current_walker);
        bricklayer(c)->roam_length = 0;
    }
    c->roam_ticks(c->user_data, *c->current_walker, 1);
}

static int32_t pyramid_site(const PharaohBricklayerLive *c, const PharaohWalkerQueryRecord *w)
{
    return c->buildings[w->laborer_site_id].building_type == PyramidType &&
        (c->terrain[w->destination_grid_offset] & PyramidTerrain) != 0;
}

static void bricklayer_go_to_site(const PharaohBricklayerLive *c, PharaohWalkerQueryRecord *w, int32_t speed)
{
    w->terrain_usage = WalkTerrainUsage;
    c->move_ticks(c->user_data, *c->current_walker, speed);
    w = bricklayer(c);
    if (w->direction == Arrived) {
        const int32_t tile = c->building_grid[w->destination_grid_offset];
        if (tile != 0) {
            const int16_t type = c->buildings[tile].building_type;
            if (type == PyramidType) {
                w->action_state = BrickRamp;
                c->reset_travel(c->user_data, *c->current_walker);
                return;
            }
            if (type != SphinxType) {
                w->action_state = BrickHome;
                return;
            }
        } else if (!pyramid_site(c, w)) {
            w->action_state = BrickHome;
            return;
        }
        w->action_state = BrickWorking;
        w->wait_ticks = 0;
    } else if (w->direction == Lost) {
        w->action_state = BrickRoaming;
        w->wait_ticks = 0;
    } else if (w->direction == Blocked) {
        c->remove_route(c->user_data, *c->current_walker);
        w = bricklayer(c);
        w->action_state = BrickRoaming;
        w->wait_ticks = 0;
    }
}

static void bricklayer_work(const PharaohBricklayerLive *c, PharaohWalkerQueryRecord *w,
    const PharaohBuildingTypeRecord *home, int32_t *started)
{
    const int32_t id = *c->current_walker;
    const int32_t tile = c->building_grid[w->destination_grid_offset];
    if (tile == 0) {
        if (pyramid_site(c, w)) {
            c->temple_work(c->user_data, w->laborer_site_id, id, BrickPhase);
        } else {
            w->action_state = BrickRoaming;
            w->wait_ticks = 0;
        }
        return;
    }
    if (home->state != BuildingInUse) {
        w->state = WalkerStateDead;
        return;
    }
    PharaohBuildingTypeRecord *const site = &c->buildings[tile];
    if (site->building_type == PyramidType) {
        if (site->pyramid_work_phase == 0) *started = 1;
        c->block_work(c->user_data, tile, id);
    } else if (site->building_type == SphinxType) {
        c->sphinx_work(c->user_data, tile, id, BrickPhase);
    } else {
        --site->monument_remaining_blocks;
        w->action_state = BrickHome;
        w->destination_x = home->road_access_x;
        w->destination_y = home->road_access_y;
    }
}

/* The waiting animation of state 11 (native jump table 0x004A87EC). It
   returns 0 when the image is left unchanged. */
static int32_t bricklayer_wait_image(const PharaohBricklayerLive *c, PharaohWalkerQueryRecord *w,
    int32_t direction)
{
    const int32_t step = (w->wait_ticks >> 1) + *c->current_walker * 13;
    switch ((step / 9) & 3) {
    case 0: w->image_id = *c->carry_image + ((step >> 2) & 1) * 8 + direction; return 1;
    case 1: w->image_id = *c->carry_image + (step % 9) * 8 + direction; return 1;
    case 2:
        if ((step & 7) != 4) return 0;
        switch (c->crt_random(c->user_data) & 3) {
        case 0: w->direction = (uint8_t)((w->direction + 1) & 7); break;
        case 1: w->direction = (uint8_t)((w->direction - 1) & 7); break;
        default: break;
        }
        w->image_id = *c->carry_image + *c->image_direction;
        return 1;
    default: w->image_id = *c->carry_image + direction; return 1;
    }
}

void pharaoh_walker_bricklayer_action_live(const PharaohBricklayerLive *c)
{
    const int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    int32_t started = 0, direction;
    const int32_t speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    if (w->wait_ticks < 0) w->wait_ticks = 0;
    if (++w->animation_frame >= BrickFrames) w->animation_frame = 0;
    w->terrain_usage = RoamTerrainUsage;
    w->use_cross_country = 0;
    w->max_roam_length = MaxRoam;
    PharaohBuildingTypeRecord *const home = &c->buildings[w->building_id];
    if (home->state != BuildingInUse || home->building_type != BrickGuildType) {
        w->state = WalkerStateDead;
        return;
    }
    switch (w->action_state) {
    case Corpse:
        c->corpse_tick(c->user_data, id);
        w = bricklayer(c);
        if (w->state == WalkerStateDead) bricklayer_dies(c, w);
        break;
    case Fighting: c->melee(c->user_data, id); break;
    case FerryGhost: w->image_id = 0; break;
    case FerryWait:
        w->animation_frame = 0;
        if (++w->wait_ticks > FerryWaitTicks) {
            w->wait_ticks = 0;
            if (!(uint8_t)c->queued_for_ferry(c->user_data, id)) bricklayer(c)->action_state = BrickRoaming;
        }
        break;
    case BrickRoaming: bricklayer_look_for_job(c, w, home); break;
    case BrickHome:
        w->terrain_usage = WalkTerrainUsage;
        c->move_ticks(c->user_data, id, speed);
        w = bricklayer(c);
        if (w->direction == Arrived || w->direction == Lost) bricklayer_dies(c, w);
        else if (w->direction == Blocked) c->remove_route(c->user_data, *c->current_walker);
        break;
    case BrickGoing: bricklayer_go_to_site(c, w, speed); break;
    case BrickWaiting:
        if (w->monument_action_120 == 0) {
            w->action_state = BrickHome;
            break;
        }
        if (++w->wait_ticks < 0) w->wait_ticks = 0;
        if (id != c->buildings[w->monument_to_building].pyramid_worker_id_64) {
            w->action_state = BrickHome;
            w->monument_action_120 = 0;
        }
        break;
    case BrickWorking: bricklayer_work(c, w, home, &started); break;
    case BrickRamp: c->walk_on_ramp(c->user_data, id, 0, BrickPhase, 14); break;
    case BrickPiece: c->select_piece(c->user_data, id, 1, BrickPhase, BrickPhase, 15); break;
    case BrickTravel:
        if (!(uint8_t)c->advance_travel(c->user_data, id, 1)) break;
        c->snap_to_target(c->user_data, *c->current_walker);
        w = bricklayer(c);
        w->action_state = c->buildings[w->monument_to_building].pyramid_work_phase == 0 ?
            BrickWaiting : BrickWorking;
        w->wait_ticks = 0;
        break;
    default: break;
    }
    w = bricklayer(c);
    direction = (int8_t)w->direction - *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) {
        direction += 8;
        *c->image_direction = direction;
    }
    if (w->action_state == Corpse) {
        w->image_id = *c->death_image + c->corpse_offsets[w->wait_ticks / 2];
    } else if (w->action_state == BrickWaiting) {
        (void)bricklayer_wait_image(c, w, direction);
    } else if (w->action_state == BrickWorking) {
        if (started && w->wait_ticks < *c->build_delay) {
            if (w->animation_frame >= 9) w->animation_frame = 0;
            w->image_id = *c->carry_image + w->animation_frame * 8 + direction;
        } else {
            w->image_id = *c->work_image + (w->wait_ticks % 23) * 8 + direction;
        }
    } else {
        w->image_id = *c->walk_image + w->animation_frame * 8 + direction;
    }
}

/* Complete C translation of Pharaoh.exe 0x004A8800 (walker type 81). States:
   4 corpse, 5 fighting, 6 ferry ghost, 7 ferry wait, 8 roaming, 9 going to
   the site, 10 waiting at the site, 11 working, 12 heading home, 13 onto the
   ramp, 14 choosing a piece, 15 travelling with it, 16 arriving with it. */
enum { StoneRoaming = 8, StoneGoing = 9, StoneWaiting = 10, StoneWorking = 11, StoneHome = 12,
    StoneRamp = 13, StonePiece = 14, StoneTravel = 15, StoneArrive = 16, StoneGuildType = 0xb3,
    StonePhase = 12, SmallTombType = 0xe5, MediumTombType = 0xea, LargeTombType = 0xeb,
    GrandTombType = 0xec };

static PharaohWalkerQueryRecord *stonemason(const PharaohStonemasonLive *c)
{
    return &c->walkers[*c->current_walker];
}

static void stonemason_dies(const PharaohStonemasonLive *c, PharaohWalkerQueryRecord *w)
{
    w->state = WalkerStateDead;
    --c->buildings[w->building_id].runtime_value_a6;
}

static void stonemason_look_for_job(const PharaohStonemasonLive *c, PharaohWalkerQueryRecord *w,
    const PharaohBuildingTypeRecord *home)
{
    ++w->wait_ticks;
    pharaoh_random_generator_advance(&c->random);
    if (w->wait_ticks > (int32_t)(c->random.values->random_1_15_bit % TaskWaitSpread) + TaskWaitBase) {
        if (c->find_job(c->user_data, w->x, w->y, *c->current_walker)) {
            stonemason(c)->action_state = StoneGoing;
            c->remove_route(c->user_data, *c->current_walker);
            stonemason(c)->roam_length = 0;
        }
        w = stonemason(c);
        w->wait_ticks = 0;
    }
    if (w->action_state != StoneRoaming) {
        w->animation_frame = 0;
        return;
    }
    if (++w->roam_length >= w->max_roam_length) {
        if (!c->road_within(c->user_data, home->x, home->y, home->size, HomeRoadRadius)) {
            stonemason(c)->action_state = Corpse;
            c->roam_ticks(c->user_data, *c->current_walker, 1);
            return;
        }
        w = stonemason(c);
        w->action_state = StoneHome;
        w->destination_x = (int16_t)*c->result_x;
        w->destination_y = (int16_t)*c->result_y;
        c->remove_route(c->user_data, *c->current_walker);
        stonemason(c)->roam_length = 0;
    }
    c->roam_ticks(c->user_data, *c->current_walker, 1);
}

static int32_t stonemason_pyramid_site(const PharaohStonemasonLive *c, const PharaohWalkerQueryRecord *w,
    int32_t grid_offset)
{
    return c->buildings[w->laborer_site_id].building_type == PyramidType &&
        (c->terrain[grid_offset] & PyramidTerrain) != 0;
}

/* The state a stonemason takes on reaching a monument tile, or 0 when the
   site is a pyramid that needs the ramp. */
static uint8_t stonemason_arrival_state(const PharaohBuildingTypeRecord *site)
{
    switch (site->building_type) {
    case PyramidType: return 0;
    case SphinxType: case ObeliskType: case ObeliskType2: return StoneWorking;
    case SunTempleType: return site->subtype != 0 ? StoneWaiting : StoneWorking;
    case CaesareumType: case LighthouseType: case LibraryType: case MausoleumType: return StoneWaiting;
    case SmallTombType: case MediumTombType: case LargeTombType: case GrandTombType: case AbuSimbelType:
        return StoneWorking;
    default: return StoneHome;
    }
}

static void stonemason_go_to_site(const PharaohStonemasonLive *c, PharaohWalkerQueryRecord *w, int32_t speed)
{
    const int32_t grid_offset = w->destination_grid_offset;
    const int32_t tile = c->building_grid[grid_offset];
    w->terrain_usage = SiteTerrainUsage;
    c->move_ticks(c->user_data, *c->current_walker, speed);
    w = stonemason(c);
    if (w->direction == Arrived) {
        if (tile != 0) {
            const uint8_t state = stonemason_arrival_state(&c->buildings[tile]);
            if (state == 0) {
                w->action_state = StoneRamp;
                c->reset_travel(c->user_data, *c->current_walker);
                return;
            }
            w->action_state = state;
            if (state != StoneHome) w->wait_ticks = 0;
        } else if (c->buildings[w->laborer_site_id].building_type != PyramidType) {
            w->action_state = StoneHome;
        } else if ((c->terrain[grid_offset] & PyramidTerrain) != 0) {
            w->action_state = StoneWorking;
            w->wait_ticks = 0;
        } else {
            c->queue_surface_refresh(c->user_data, w->laborer_site_id);
            c->publish_surface_queue(c->user_data);
            stonemason(c)->action_state = StoneHome;
        }
    } else if (w->direction == Lost || w->direction == Blocked) {
        const PharaohBuildingTypeRecord *const site = &c->buildings[w->laborer_site_id];
        if (stonemason_pyramid_site(c, w, grid_offset)) {
            c->detach_from_tile(c->user_data, *c->current_walker);
            w = stonemason(c);
            w->x = w->destination_x;
            w->y = w->destination_y;
            w->grid_offset = w->destination_grid_offset;
            c->attach_to_tile(c->user_data, *c->current_walker);
            w = stonemason(c);
            w->action_state = StoneWorking;
            w->wait_ticks = 0;
            return;
        }
        c->remove_route(c->user_data, *c->current_walker);
        w = stonemason(c);
        switch (site->building_type) {
        case LibraryType: case AbuSimbelType: case CaesareumType: case LighthouseType: break;
        default: w->action_state = StoneRoaming; break;
        }
        w->wait_ticks = 0;
    }
}

static void stonemason_wait(const PharaohStonemasonLive *c, PharaohWalkerQueryRecord *w)
{
    const int32_t id = *c->current_walker;
    const int32_t tile = c->building_grid[w->destination_grid_offset];
    if (++w->wait_ticks < 0) w->wait_ticks = 0;
    if ((int8_t)w->direction > 7) {
        pharaoh_random_generator_advance(&c->random);
        w->direction = (uint8_t)(c->random.values->random_1_3_bit & 7);
    }
    const PharaohBuildingTypeRecord *const site = &c->buildings[tile];
    switch (site->building_type) {
    case PyramidType:
        if (w->monument_action_120 == 0) {
            w->action_state = StoneHome;
        } else if (id != site->pyramid_worker_id_64) {
            w->action_state = StoneHome;
            w->monument_action_120 = 0;
        }
        break;
    case SunTempleType: case SmallTombType: case MediumTombType: case LargeTombType: case GrandTombType:
    case MausoleumType:
        if (id != site->monument_worker_id) w->action_state = StoneHome;
        break;
    case CaesareumType: case LighthouseType: case LibraryType:
        if (id != c->buildings[tile - site->subtype].monument_worker_id) w->action_state = StoneHome;
        break;
    default:
        c->remove_route(c->user_data, id);
        w = stonemason(c);
        w->action_state = StoneRoaming;
        w->wait_ticks = 0;
        break;
    }
}

static void stonemason_work(const PharaohStonemasonLive *c, PharaohWalkerQueryRecord *w,
    const PharaohBuildingTypeRecord *home, int32_t *started)
{
    const int32_t id = *c->current_walker;
    const int32_t grid_offset = w->destination_grid_offset;
    const int32_t tile = c->building_grid[grid_offset];
    if (tile == 0) {
        if (stonemason_pyramid_site(c, w, grid_offset)) {
            c->temple_work(c->user_data, w->laborer_site_id, id, StonePhase);
        } else {
            w->action_state = StoneRoaming;
            w->wait_ticks = 0;
        }
        return;
    }
    PharaohBuildingTypeRecord *const site = &c->buildings[tile];
    switch (site->building_type) {
    case PyramidType:
        if (site->pyramid_work_phase == 0) *started = 1;
        c->block_work(c->user_data, tile, id);
        break;
    case SphinxType: c->sphinx_work(c->user_data, tile, id, StonePhase); break;
    case ObeliskType: case ObeliskType2: c->obelisk_work(c->user_data, tile, id, StonePhase); break;
    case SunTempleType: c->sun_temple_work(c->user_data, tile, id, StonePhase); break;
    case CaesareumType: c->caesareum_work(c->user_data, c->caesareum, tile, id, StonePhase); break;
    case SmallTombType: c->royal_tomb_work(c->user_data, c->small_tomb, tile, id, StonePhase); break;
    case MediumTombType: c->royal_tomb_work(c->user_data, c->medium_tomb, tile, id, StonePhase); break;
    case LargeTombType: c->royal_tomb_work(c->user_data, c->large_tomb, tile, id, StonePhase); break;
    case GrandTombType: c->royal_tomb_work(c->user_data, c->grand_tomb, tile, id, StonePhase); break;
    case LighthouseType: c->lighthouse_work(c->user_data, c->lighthouse, tile, id, StonePhase); break;
    case LibraryType: c->library_work(c->user_data, c->library, tile, id, StonePhase); break;
    case AbuSimbelType: c->abu_simbel_work(c->user_data, c->abu_simbel, tile, id, StonePhase); break;
    case MausoleumType: c->mausoleum_work(c->user_data, tile, id, StonePhase); break;
    default:
        --site->monument_remaining_blocks;
        w->action_state = StoneHome;
        w->destination_x = home->road_access_x;
        w->destination_y = home->road_access_y;
        break;
    }
}

static void stonemason_go_home(const PharaohStonemasonLive *c, PharaohWalkerQueryRecord *w,
    const PharaohBuildingTypeRecord *home, int32_t speed)
{
    if (w->destination_x != home->road_access_x || w->destination_y != home->road_access_y) {
        w->destination_x = home->road_access_x;
        w->destination_y = home->road_access_y;
        c->remove_route(c->user_data, *c->current_walker);
    }
    c->move_ticks(c->user_data, *c->current_walker, speed);
    w = stonemason(c);
    if (w->direction != Arrived && w->direction != Lost && w->direction != Blocked) return;
    if (w->direction == Blocked) {
        c->remove_route(c->user_data, *c->current_walker);
        w = stonemason(c);
    }
    stonemason_dies(c, w);
}

/* The waiting animation of state 10 (native jump table 0x004A9718). */
static void stonemason_wait_image(const PharaohStonemasonLive *c, PharaohWalkerQueryRecord *w,
    int32_t direction)
{
    const int32_t step = (w->wait_ticks >> 1) + *c->current_walker * 13;
    switch ((step / 12) & 3) {
    case 0: w->image_id = *c->carry_image + ((step >> 2) & 1) * 8 + direction; break;
    case 1: w->image_id = *c->carry_image + (step % 12) * 8 + direction; break;
    case 2:
        if ((step & 7) != 4) break;
        w = stonemason(c);
        switch (c->crt_random(c->user_data) & 3) {
        case 0: w->direction = (uint8_t)((w->direction + 1) & 7); break;
        case 1: w->direction = (uint8_t)((w->direction - 1) & 7); break;
        default: break;
        }
        w->image_id = *c->carry_image + *c->image_direction;
        break;
    default: w->image_id = *c->carry_image + direction; break;
    }
}

void pharaoh_walker_stonemason_action_live(const PharaohStonemasonLive *c)
{
    const int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    int32_t started = 0, direction;
    if (w->wait_ticks < 0) w->wait_ticks = 0;
    if (++w->animation_frame >= BrickFrames) w->animation_frame = 0;
    w->terrain_usage = RoamTerrainUsage;
    w->use_cross_country = 0;
    w->is_ghost = 0;
    w->max_roam_length = MaxRoam;
    const int32_t speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    PharaohBuildingTypeRecord *const home = &c->buildings[w->building_id];
    if (home->state != BuildingInUse || home->building_type != StoneGuildType) {
        w->state = WalkerStateDead;
        return;
    }
    if (w->monument_action_120 > 0) {
        const PharaohBuildingTypeRecord *const monument = &c->buildings[w->monument_to_building];
        if (monument->building_type != PyramidType || monument->state == 0) {
            w->action_state = StoneHome;
            w->monument_action_120 = 0;
        }
    }
    switch (w->action_state) {
    case Corpse:
        c->corpse_tick(c->user_data, id);
        w = stonemason(c);
        if (w->state == WalkerStateDead) stonemason_dies(c, w);
        break;
    case Fighting: c->melee(c->user_data, id); break;
    case FerryGhost: w->image_id = 0; break;
    case FerryWait:
        w->animation_frame = 0;
        if (++w->wait_ticks > FerryWaitTicks) {
            w->wait_ticks = 0;
            if (!(uint8_t)c->queued_for_ferry(c->user_data, id)) stonemason(c)->action_state = StoneRoaming;
        }
        break;
    case StoneRoaming: stonemason_look_for_job(c, w, home); break;
    case StoneGoing: stonemason_go_to_site(c, w, speed); break;
    case StoneWaiting: stonemason_wait(c, w); break;
    case StoneWorking: stonemason_work(c, w, home, &started); break;
    case StoneHome: stonemason_go_home(c, w, home, speed); break;
    case StoneRamp: c->walk_on_ramp(c->user_data, id, 0, StonePhase, StonePiece); break;
    case StonePiece: c->select_piece(c->user_data, id, 1, StonePhase, StoneArrive, StoneTravel); break;
    case StoneArrive: c->arrive_part(c->user_data, id); break;
    case StoneTravel:
        if (!(uint8_t)c->advance_travel(c->user_data, id, 1)) break;
        c->snap_to_target(c->user_data, *c->current_walker);
        w = stonemason(c);
        w->action_state = c->buildings[w->monument_to_building].pyramid_work_phase != 0 ?
            StoneWorking : StoneWaiting;
        w->wait_ticks = 0;
        break;
    default: break;
    }
    w = stonemason(c);
    direction = (int8_t)w->direction - *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) {
        direction += 8;
        *c->image_direction = direction;
    }
    if (w->action_state == Corpse) {
        w->image_id = *c->death_image + c->corpse_offsets[w->wait_ticks / 2];
    } else if (w->action_state == StoneWaiting) {
        stonemason_wait_image(c, w, direction);
    } else if (w->action_state == StoneWorking) {
        if (started && w->wait_ticks < *c->build_delay) {
            w->image_id = *c->carry_image + w->animation_frame * 8 + direction;
        } else {
            if (w->animation_frame >= 7) w->animation_frame = 0;
            w->image_id = *c->work_image + w->animation_frame * 8 + direction;
        }
    } else {
        w->image_id = *c->walk_image + w->animation_frame * 8 + direction;
    }
}
