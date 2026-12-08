#include "pharaoh/walker/frog_live.h"
#include "pharaoh/core/native_field_view.h"
#include "pharaoh/runtime/format_unbounded.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohBuildingTypeRecord,immigrant_walker_id)==0x2e && offsetof(PharaohBuildingTypeRecord,house_population)==0x1c &&
    offsetof(PharaohBuildingTypeRecord,distance_from_entry)==0x20 && offsetof(PharaohWalkerQueryRecord,related_building_id_5c)==0x5c &&
    offsetof(PharaohWalkerQueryRecord,cross_country_terrain_timer)==0x40, "frog fields");

enum { Corpse = 4, Waiting = 8, Hopping = 9, Jumping = 10, FrogFrames = 9, FrogTerrainUsage = 6,
    HomeRoadRadius = 2, HopChance = 50, BlockedWaitTicks = 1, PlagueDivisor = 51, PlagueTickUnit = 16,
    HouseFrogState = 0x87, HouseFrogTicks = 0xf0, FrogStateReached = 2,
    Arrived = 8, Blocked = 9, Lost = 10, WalkerStateDead = 2, BuildingInUse = 1 };

static PharaohWalkerQueryRecord *frog(const PharaohFrogLive *c)
{
    return &c->walkers[*c->current_walker];
}

static void frog_debug(const PharaohFrogLive *c, const char *format, int32_t id)
{
    char text[0x1f4];
    pharaoh_format_unbounded(text, format, id);
    c->output_debug(c->user_data, text);
}

static void frog_hop(const PharaohFrogLive *c, PharaohBuildingTypeRecord *home, int32_t speed)
{
    PharaohWalkerQueryRecord *w = frog(c);
    w->is_ghost = 0;
    pharaoh_random_generator_advance(&c->random);
    if ((int32_t)(c->random.values->random_1_15_bit % 100u) < HopChance)
        c->move_ticks(c->user_data, *c->current_walker, speed);
    w = frog(c);
    if (w->direction == Blocked) {
        w->action_state = Waiting;
        w->wait_ticks = BlockedWaitTicks;
        c->remove_route(c->user_data, *c->current_walker);
    } else if (w->direction == Lost) {
        frog_debug(c, "Trapped frog %d\n", *c->current_walker);
        home->immigrant_walker_id = 0;
        home->distance_from_entry = 0;
        frog(c)->state = WalkerStateDead;
    } else if (w->direction == Arrived) {
        w->action_state = Jumping;
        w->destination_x = home->x;
        w->destination_y = home->y;
        c->set_cross_country(c->user_data, *c->current_walker, w->cross_country_x, w->cross_country_y,
            w->destination_x * 15, w->destination_y * 15, 0);
        frog(c)->roam_length = 0;
    }
}

static void frog_jump(const PharaohFrogLive *c, PharaohBuildingTypeRecord *home)
{
    PharaohWalkerQueryRecord *w = frog(c);
    int32_t ticks;
    w->use_cross_country = 1;
    w->is_ghost = 1;
    if (c->move_cross_country(c->user_data, *c->current_walker, 1) == 1) {
        frog(c)->state = WalkerStateDead;
        c->spawn_displaced(c->user_data, *c->current_player, home->x, home->y, home->house_population);
        ticks = *c->plague_countdown / PlagueDivisor / PlagueTickUnit;
        home->house_population = 0;
        ((uint8_t *)home)[HouseFrogState] = FrogStateReached;
        pharaoh_nv_set_i32((uint8_t *)home, HouseFrogTicks, ticks < 1 ? 1 : ticks);
        home->immigrant_walker_id = 0;
        frog_debug(c, "Frog %d reached house\n", *c->current_walker);
    }
    w = frog(c);
    w->is_ghost = w->cross_country_terrain_timer ? 1 : 0;
}

void pharaoh_walker_frog_action_live(const PharaohFrogLive *c)
{
    int32_t id = *c->current_walker, speed, direction;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    PharaohBuildingTypeRecord *home;
    w->terrain_usage = FrogTerrainUsage;
    w->cart_image_id = 0;
    speed = c->walker_type_stats[w->type * 14 + 7];
    home = &c->buildings[w->related_building_id_5c];
    if (home->state != BuildingInUse || home->immigrant_walker_id != id || home->house_size == 0) {
        w->state = WalkerStateDead;
        return;
    }
    if (++w->animation_frame >= FrogFrames) w->animation_frame = 0;
    switch (w->action_state) {
    case Corpse: c->corpse_tick(c->user_data, id); break;
    case Waiting:
        w->is_ghost = 1;
        w->animation_frame = 0;
        if (--w->wait_ticks > 0) break;
        if (!c->road_within(c->user_data, home->x, home->y, home->size, HomeRoadRadius)) {
            frog(c)->state = WalkerStateDead;
            break;
        }
        w = frog(c);
        w->action_state = Hopping;
        w->destination_x = (int16_t)*c->result_x;
        w->destination_y = (int16_t)*c->result_y;
        w->roam_length = 0;
        break;
    case Hopping: frog_hop(c, home, speed); break;
    case Jumping: frog_jump(c, home); break;
    default: w->action_state = Waiting; break;
    }
    w = frog(c);
    direction = (int8_t)w->direction - *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) {
        direction += 8;
        *c->image_direction = direction;
    }
    if (w->action_state == Corpse)
        w->image_id = *c->death_image + c->corpse_offsets[w->wait_ticks / 2];
    else
        w->image_id = *c->walk_image + w->animation_frame * 8 + direction;
}
