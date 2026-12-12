#include "pharaoh/walker/wall_sentry_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,use_cross_country)==0x0c && offsetof(PharaohWalkerQueryRecord,attack_timer)==0x6b &&
    offsetof(PharaohWalkerQueryRecord,current_height)==0x78 && offsetof(PharaohWalkerQueryRecord,cross_country_terrain_timer)==0x40 &&
    offsetof(PharaohWalkerQueryRecord,max_roam_length)==0x42 && offsetof(PharaohWalkerQueryRecord,grid_offset)==0x20 &&
    offsetof(PharaohBuildingTypeRecord,walker_id)==0x2a, "wall sentry layout");

enum { WalkerDead = 2, BuildingInUse = 1, RouteReached = 8, RouteFinished = 9, RouteLost = 10,
    Javelin = 60, WallTerrain = 0x4000, GatehouseTerrain = 0x8000,
    WalkGroup = 93, CorpseGroup = 94, ShootGroup = 95 /* 0x00F55E9C, 0x00F55EA4, 0x00F55EAC */ };

static PharaohWalkerQueryRecord *current(const PharaohWallSentryLive *c)
{
    return &c->walkers[*c->current_walker];
}

static int on_tower(uint8_t state)
{
    return state == WallSentryActionClimbing || state == WalkerActionWaitingForFerry || state == WalkerActionOnFerry;
}

static void return_home(const PharaohWallSentryLive *c)
{
    PharaohWalkerQueryRecord *w = current(c);

    w->action_state = WallSentryActionReturning;
    w->destination_x = w->source_x;
    w->destination_y = w->source_y;
    c->detach_slot(c->user_data, *c->current_walker);
}

static void climb(const PharaohWallSentryLive *c, const PharaohBuildingTypeRecord *tower, int32_t speed)
{
    PharaohWalkerQueryRecord *w = current(c);

    w->terrain_usage = 10;
    w->is_ghost = 0;
    w->high_layer_077 = 0;
    c->move(c->user_data, *c->current_walker, speed);
    w = current(c);
    if (w->direction == RouteFinished || w->direction == RouteLost) {
        w->state = WalkerDead;
    } else if (w->direction == RouteReached) {
        c->detach_from_tile(c->user_data, *c->current_walker);
        w = current(c);
        w->x = w->source_x = tower->x;
        w->y = w->source_y = tower->y;
        w->grid_offset = *c->grid_origin + w->x + w->y * 228;
        c->attach_to_tile(c->user_data, *c->current_walker);
        current(c)->action_state = WallSentryActionPatrolling;
        c->detach_slot(c->user_data, *c->current_walker);
    }
}

static void shoot(const PharaohWallSentryLive *c)
{
    PharaohWalkerQueryRecord *w;
    const int32_t *stats;

    c->advance_ticks(c->user_data, *c->current_walker, 1);
    w = current(c);
    ++w->attack_timer;
    stats = c->walker_type_stats + w->type * 14;
    if ((int32_t)w->attack_timer <= stats[6]) return;
    if (c->find_target(c->user_data, *c->current_walker, stats[5]) == 0) {
        return_home(c);
        return;
    }
    c->play_sound(c->user_data, *c->current_walker, 9, 2);
    w = current(c);
    w->direction = (uint8_t)c->target_direction(c->user_data, w->x, w->y, *c->result_x, *c->result_y);
    w->attack_timer = 0;
    c->create_projectile(c->user_data, *c->current_walker, w->x, w->y, *c->result_x, *c->result_y, Javelin);
}

static void image(const PharaohWallSentryLive *c, PharaohWalkerQueryRecord *w)
{
    int32_t dir = (int8_t)w->direction - *c->orientation;

    *c->image_direction = dir;
    if (dir < 0) *c->image_direction = dir += 8;
    if (w->action_state == WalkerActionDying)
        w->image_id = c->image_groups[CorpseGroup][0] + c->corpse_offsets[w->wait_ticks / 2];
    else if (w->action_state == WallSentryActionShooting)
        w->image_id = c->image_groups[ShootGroup][0] + c->shot_offsets[w->attack_timer >> 1] * 8 + dir;
    else
        w->image_id = c->image_groups[WalkGroup][0] + w->animation_frame * 8 + dir;
}

void pharaoh_walker_wall_sentry_action_live(const PharaohWallSentryLive *c)
{
    int32_t id = *c->current_walker, speed;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    const PharaohBuildingTypeRecord *tower;
    uint32_t terrain;

    w->terrain_usage = 4;
    w->use_cross_country = 0;
    w->is_ghost = 1;
    w->high_layer_077 = 10;
    w->max_roam_length = 800;
    speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    tower = &c->buildings[w->building_id];
    if (tower->state != BuildingInUse || tower->walker_id != id) w->state = WalkerDead;
    if (++w->animation_frame >= 12) w->animation_frame = 0;
    if (!on_tower(w->action_state)) c->check_target(c->user_data, id);
    id = *c->current_walker;
    w = &c->walkers[id];
    switch (w->action_state) {
    case WalkerActionFighting:
        c->play_sound(c->user_data, id, 9, 2);
        c->melee(c->user_data, *c->current_walker);
        break;
    case WalkerActionDying:
        c->corpse_tick(c->user_data, id);
        break;
    case WallSentryActionPatrolling:
        w->animation_frame = 0;
        if (++w->wait_ticks <= 40) break;
        w->wait_ticks = 0;
        if (c->find_roam_tile(c->user_data, id) == 0) break;
        w = current(c);
        w->action_state = WallSentryActionWalking;
        w->destination_x = (int16_t)*c->result_x;
        w->destination_y = (int16_t)*c->result_y;
        c->detach_slot(c->user_data, *c->current_walker);
        break;
    case WallSentryActionClimbing:
        climb(c, tower, speed);
        break;
    case WallSentryActionWalking:
        c->move(c->user_data, id, speed);
        w = current(c);
        if (w->direction == RouteFinished || w->direction == RouteLost) w->action_state = WallSentryActionPatrolling;
        else if (w->direction == RouteReached) return_home(c);
        break;
    case WallSentryActionReturning:
        c->move(c->user_data, id, speed);
        w = current(c);
        if (w->direction == RouteFinished || w->direction == RouteLost) w->state = WalkerDead;
        else if (w->direction == RouteReached) w->action_state = WallSentryActionPatrolling;
        break;
    case WallSentryActionShooting:
        shoot(c);
        break;
    case WalkerActionOnFerry:
        w->terrain_usage = 10;
        w->image_id = 0;
        w->cart_image_id = 0;
        break;
    case WalkerActionWaitingForFerry:
        w->terrain_usage = 10;
        w->animation_frame = 0;
        if (++w->wait_ticks <= 100) break;
        w->wait_ticks = 0;
        if ((uint8_t)c->queued_for_ferry(c->user_data, id) != 0) break;
        current(c)->state = WalkerDead;
        break;
    default:
        w->action_state = WallSentryActionPatrolling;
        break;
    }
    w = current(c);
    terrain = c->terrain[w->grid_offset];
    if ((terrain & WallTerrain) != 0) w->current_height = 18;
    else if ((terrain & GatehouseTerrain) != 0) w->cross_country_terrain_timer = 24;
    else if (!on_tower(w->action_state)) w->state = WalkerDead;
    if (w->cross_country_terrain_timer != 0) {
        --w->cross_country_terrain_timer;
        w->high_layer_077 = 0;
    }
    image(c, w);
}
