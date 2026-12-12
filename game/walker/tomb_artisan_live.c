#include "pharaoh/walker/tomb_artisan_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/core/native_field_view.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohBuildingTypeRecord,runtime_value_a6)==0xa6 &&
    offsetof(PharaohWalkerQueryRecord,destination_grid_offset)==0x28 && offsetof(PharaohWalkerQueryRecord,max_roam_length)==0x42,
    "tomb artisan fields");

enum { ArtisanFrames = 12, MaxRoam = 0x200, GhostTicks = 10,
    TaskWaitBase = 30, TaskWaitSpread = 30, FerryWaitTicks = 100,
    GuildType = 0xe7, SmallTombType = 0xe5, MediumTombType = 0xea, LargeTombType = 0xeb, GrandTombType = 0xec,
    RoamTerrainUsage = 1, WalkTerrainUsage = 3, TombTerrainUsage = 7, HomeRoadRadius = 2,
    Arrived = 8, Blocked = 9, Lost = 10, WalkerStateDead = 2, BuildingInUse = 1 };

static PharaohWalkerQueryRecord *artisan(const PharaohTombArtisanLive *c)
{
    return &c->walkers[*c->current_walker];
}

static int32_t is_royal_tomb(const PharaohTombArtisanLive *c, int32_t building_id)
{
    int16_t type;
    if (building_id == 0) return 0;
    type = c->buildings[building_id].building_type;
    return type == SmallTombType || type == MediumTombType || type == LargeTombType || type == GrandTombType;
}

/* The guild counts its artisans in +0xA6. */
static void leave_guild(const PharaohTombArtisanLive *c, int32_t guild)
{
    --c->buildings[guild].runtime_value_a6;
}

static void artisan_roam(const PharaohTombArtisanLive *c, PharaohWalkerQueryRecord *w)
{
    const PharaohBuildingTypeRecord *home;
    if (++w->roam_length < w->max_roam_length) {
        c->roam_ticks(c->user_data, *c->current_walker, 1);
        return;
    }
    home = &c->buildings[w->building_id];
    if (!c->road_within(c->user_data, home->x, home->y, home->size, HomeRoadRadius)) {
        w->action_state = WalkerActionDying;
        c->roam_ticks(c->user_data, *c->current_walker, 1);
        return;
    }
    w = artisan(c);
    w->action_state = TombArtisanActionReturning;
    w->destination_x = (int16_t)*c->result_x;
    w->destination_y = (int16_t)*c->result_y;
    c->remove_route(c->user_data, *c->current_walker);
    artisan(c)->roam_length = 0;
    c->roam_ticks(c->user_data, *c->current_walker, 1);
}

static void artisan_look_for_task(const PharaohTombArtisanLive *c, PharaohWalkerQueryRecord *w)
{
    int32_t id = *c->current_walker;
    if (w->is_ghost) {
        if (++w->wait_ticks > GhostTicks) w->is_ghost = 0;
        return;
    }
    ++w->wait_ticks;
    pharaoh_random_generator_advance(&c->random);
    if (w->wait_ticks > (int32_t)(c->random.values->random_1_15_bit % TaskWaitSpread) + TaskWaitBase) {
        if (c->find_paint_task(c->user_data, w->x, w->y, id) ||
            (w = artisan(c), c->find_lamp_task(c->user_data, w->x, w->y, *c->current_walker))) {
            artisan(c)->action_state = TombArtisanActionGoingToTomb;
            c->remove_route(c->user_data, *c->current_walker);
            artisan(c)->roam_length = 0;
        }
        w = artisan(c);
        w->wait_ticks = 0;
    }
    if (w->action_state == TombArtisanActionRoaming) artisan_roam(c, w);
    else w->animation_frame = 0;
}

static void artisan_go_to_tomb(const PharaohTombArtisanLive *c, PharaohWalkerQueryRecord *w, int32_t speed)
{
    int32_t tile = c->building_grid[w->destination_grid_offset];
    w->is_ghost = 0;
    w->terrain_usage = WalkTerrainUsage;
    if (is_royal_tomb(c, tile)) w->terrain_usage = TombTerrainUsage;
    c->move_ticks(c->user_data, *c->current_walker, speed);
    w = artisan(c);
    if (w->direction == Arrived) {
        if (is_royal_tomb(c, tile)) {
            w->action_state = TombArtisanActionWorking;
            w->wait_ticks = 0;
        } else {
            w->action_state = TombArtisanActionReturning;
        }
    } else if (w->direction == Lost) {
        w->action_state = TombArtisanActionRoaming;
        w->wait_ticks = 0;
    } else if (w->direction == Blocked) {
        c->remove_route(c->user_data, *c->current_walker);
    }
}

/* The grand tomb is worked through the medium tomb object, as in the native table. */
static void artisan_work(const PharaohTombArtisanLive *c, PharaohWalkerQueryRecord *w)
{
    int32_t tile = c->building_grid[w->destination_grid_offset];
    const PharaohBuildingTypeRecord *home;
    w->is_ghost = 0;
    if (tile == 0) {
        w->action_state = TombArtisanActionRoaming;
        w->wait_ticks = 0;
        return;
    }
    home = &c->buildings[w->building_id];
    if (home->state != BuildingInUse) {
        w->state = WalkerStateDead;
        return;
    }
    switch (c->buildings[tile].building_type) {
    case SmallTombType: c->work_tick(c->user_data, c->small_tomb, tile, *c->current_walker, TombArtisanActionReturning); break;
    case MediumTombType: case GrandTombType:
        c->work_tick(c->user_data, c->medium_tomb, tile, *c->current_walker, TombArtisanActionReturning); break;
    case LargeTombType: c->work_tick(c->user_data, c->large_tomb, tile, *c->current_walker, TombArtisanActionReturning); break;
    default:
        w->action_state = TombArtisanActionReturning;
        w->destination_x = home->road_access_x;
        w->destination_y = home->road_access_y;
        break;
    }
}

void pharaoh_walker_tomb_artisan_action_live(const PharaohTombArtisanLive *c)
{
    int32_t id = *c->current_walker, speed, direction;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    PharaohBuildingTypeRecord *home;
    if (++w->animation_frame >= ArtisanFrames) w->animation_frame = 0;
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
    case WalkerActionDying:
        c->corpse_tick(c->user_data, id);
        w = artisan(c);
        if (w->state == WalkerStateDead) {
            leave_guild(c, w->building_id);
            c->buildings[w->building_id].guild_active_task = 0;
        }
        break;
    case WalkerActionFighting:
        w->is_ghost = 0;
        c->melee(c->user_data, id);
        break;
    case WalkerActionOnFerry: w->image_id = 0; break;
    case WalkerActionWaitingForFerry:
        w->animation_frame = 0;
        if (++w->wait_ticks > FerryWaitTicks) {
            w->wait_ticks = 0;
            if (!(uint8_t)c->queued_for_ferry(c->user_data, id)) artisan(c)->action_state = TombArtisanActionRoaming;
        }
        break;
    case TombArtisanActionRoaming: artisan_look_for_task(c, w); break;
    case TombArtisanActionGoingToTomb: artisan_go_to_tomb(c, w, speed); break;
    case TombArtisanActionWorking: artisan_work(c, w); break;
    case TombArtisanActionReturning:
        w->is_ghost = 0;
        w->terrain_usage = TombTerrainUsage;
        c->move_ticks(c->user_data, id, speed);
        w = artisan(c);
        if (w->direction == Arrived || w->direction == Lost || w->direction == Blocked) {
            if (w->direction == Blocked) {
                c->remove_route(c->user_data, *c->current_walker);
                w = artisan(c);
            }
            w->state = WalkerStateDead;
            leave_guild(c, w->building_id);
        }
        break;
    default: break;
    }
    w = artisan(c);
    direction = (int8_t)w->direction - *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) {
        direction += 8;
        *c->image_direction = direction;
    }
    if (w->action_state == WalkerActionDying)
        w->image_id = *c->death_image + c->corpse_offsets[w->wait_ticks / 2];
    else if (w->action_state == TombArtisanActionWorking)
        w->image_id = *c->work_image + (w->animation_frame >> 1) * 8 + direction;
    else
        w->image_id = *c->walk_image + w->animation_frame * 8 + direction;
}
