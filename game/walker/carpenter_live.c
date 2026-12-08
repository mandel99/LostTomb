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
    speed = c->walker_type_stats[w->type * 14 + 7];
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
