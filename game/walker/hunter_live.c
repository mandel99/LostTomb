#include "pharaoh/walker/hunter_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include <stddef.h>
#include "pharaoh/walker/walker_state_ids.h"
_Static_assert(offsetof(PharaohWalkerQueryRecord,hunter_building_id)==0x138 && offsetof(PharaohWalkerQueryRecord,action_state_before_6_7)==0x10 &&
    offsetof(PharaohBuildingTypeRecord,storage_link_amount)==0x3c, "hunter fields");

enum { HunterFrames = 12, ShotFrames = 12, SearchRange = 1000, ChaseRange = 6, HomeSearchRange = 100,
    ShootDistance = 2, ShootTicks = 300, SoundTick = 9, ArrowProjectile = 0x4a, RetryTicks = 20,
    PackTicks = 18, FerryWaitTicks = 100, CarcassAmount = 100, HunterTerrainUsage = 3,
    Arrived = 8, Blocked = 9, Lost = 10, BuildingInUse = 1 };

/* Image groups per palette: walk, death, shoot, carry, pack, fight, carrying fight. */
static const int32_t HunterGroups[3][7] = {
    { 0xdf, 0xe0, 0xe1, 0xdf, 0xdf, 0xe1, 0xe1 },
    { 0x265, 0x266, 0x267, 0x26b, 0x26a, 0x268, 0x269 },
    { 0x54, 0x55, 0x56, 0x5a, 0x59, 0x57, 0x58 } };
enum { GroupWalk, GroupDeath, GroupShoot, GroupCarry, GroupPack, GroupFight, GroupCarryFight };

static PharaohWalkerQueryRecord *hunter(const PharaohHunterLive *c)
{
    return &c->walkers[*c->current_walker];
}

static void hunter_go_home(const PharaohHunterLive *c, PharaohWalkerQueryRecord *w, int32_t action)
{
    const PharaohBuildingTypeRecord *home = &c->buildings[w->building_id];
    w->action_state = (uint8_t)action;
    w->destination_x = home->road_access_x;
    w->destination_y = home->road_access_y;
}

/* Native leaves game that is already being carried off (action 12) unclaimed. */
static void hunter_chase(const PharaohHunterLive *c, int32_t prey)
{
    int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id], *p = &c->walkers[prey];
    w->destination_x = p->x;
    w->destination_y = p->y;
    w->hunter_prey_id = (int16_t)prey;
    c->remove_route(c->user_data, id);
    if (p->action_state == HunterActionReturning) return;
    w = hunter(c);
    p->hunter_building_id = w->building_id;
    w->action_state = HunterActionChasing;
}

static void hunter_close_in(const PharaohHunterLive *c, int32_t prey)
{
    PharaohWalkerQueryRecord *w, *p = &c->walkers[prey];
    int32_t dx, dy;
    c->remove_route(c->user_data, *c->current_walker);
    w = hunter(c);
    w->destination_x = p->x;
    w->destination_y = p->y;
    if (p->action_state == HunterActionReturning) return;
    p->hunter_building_id = w->building_id;
    dx = w->x > p->x ? w->x - p->x : w->x < p->x ? p->x - w->x : 0;
    *c->distance_x = dx;
    dy = w->y > p->y ? w->y - p->y : w->y < p->y ? p->y - w->y : 0;
    *c->distance_y = dy;
    if ((dx < dy ? dy : dx) > ShootDistance) return;
    w->destination_x = p->x;
    w->destination_y = p->y;
    w->direction = (uint8_t)c->target_direction(c->user_data, w->x, w->y, p->x, p->y);
    w->action_state = HunterActionShooting;
    w->wait_ticks = 0;
}

static void hunter_route_end(const PharaohHunterLive *c, PharaohWalkerQueryRecord *w)
{
    if (w->direction == Blocked) c->remove_route(c->user_data, *c->current_walker);
    else if (w->direction == Lost) w->state = WalkerStateDead;
}

static void hunter_image(const PharaohHunterLive *c, int32_t shot_frame)
{
    PharaohWalkerQueryRecord *w = hunter(c);
    const int32_t *g = HunterGroups[*c->palette < 2 ? *c->palette : 2];
    int32_t direction = (int8_t)w->direction - *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) *c->image_direction = direction + 8;
#define GROUP(n) c->image_groups[g[n] * 2]
    switch (w->action_state) {
    case WalkerActionDying: w->image_id = GROUP(GroupDeath) + c->corpse_offsets[w->wait_ticks / 2]; return;
    case WalkerActionFighting:
        w->image_id = GROUP(w->action_state_before_6_7 == HunterActionReturning ? GroupCarryFight : GroupFight) +
            w->animation_frame * 8 + *c->image_direction;
        return;
    case WalkerActionOnFerry: return;
    case WalkerActionWaitingForFerry:
        w->image_id = GROUP(w->action_state_before_6_7 == HunterActionReturning ? GroupCarry : GroupWalk) + *c->image_direction;
        return;
    case HunterActionPacking: w->image_id = GROUP(GroupPack) + w->wait_ticks * 8 + *c->image_direction; return;
    case HunterActionReturning: w->image_id = GROUP(GroupCarry) + w->animation_frame * 8 + *c->image_direction; return;
    case HunterActionResting: w->image_id = 0; return;
    case HunterActionShooting: w->image_id = GROUP(GroupShoot) + shot_frame * 8 + *c->image_direction; return;
    default: w->image_id = GROUP(GroupWalk) + w->animation_frame * 8 + *c->image_direction; return;
    }
#undef GROUP
}

void pharaoh_walker_hunter_action_live(const PharaohHunterLive *c)
{
    int32_t id = *c->current_walker, speed, prey, wrapped = 0, shot_frame = 0, limit;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    w->terrain_usage = HunterTerrainUsage;
    w->use_cross_country = 0;
    w->is_ghost = 0;
    speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    if (c->buildings[w->building_id].state != BuildingInUse) {
        w->state = WalkerStateDead;
        return;
    }
    if (++w->animation_frame >= HunterFrames) {
        w->animation_frame = 0;
        wrapped = 1;
    }
    switch (w->action_state) {
    case WalkerActionFighting: c->melee(c->user_data, id); break;
    case WalkerActionDying: c->corpse_tick(c->user_data, id); break;
    case HunterActionResting:
        w->is_ghost = 1;
        if (--w->wait_ticks <= 0) {
            w->action_state = HunterActionSearching;
            w->animation_frame = 0;
        }
        break;
    case HunterActionSearching:
        --w->wait_ticks;
        w->direction = w->previous_direction;
        if (w->wait_ticks > 0) break;
        prey = c->find_prey(c->user_data, w->x, w->y, SearchRange);
        if (prey) {
            hunter_chase(c, prey);
            break;
        }
        w = hunter(c);
        hunter_go_home(c, w, HunterActionGoingHome);
        if (w->destination_x == w->x && w->destination_y == w->y) {
            w->is_ghost = 1;
            w->state = WalkerStateDead;
            return;
        }
        c->remove_route(c->user_data, *c->current_walker);
        break;
    case HunterActionChasing:
        c->move_ticks(c->user_data, id, speed);
        w = hunter(c);
        if (w->direction == Blocked) {
            c->remove_route(c->user_data, *c->current_walker);
            w = hunter(c);
            w->action_state = HunterActionSearching;
            w->wait_ticks = RetryTicks;
        } else if (w->direction == Lost) {
            w->state = WalkerStateDead;
        } else if (wrapped || w->direction == Arrived) {
            prey = c->find_prey(c->user_data, w->x, w->y, ChaseRange);
            if (prey) {
                hunter_close_in(c, prey);
            } else {
                w = hunter(c);
                if (w->direction == Arrived) hunter_go_home(c, w, HunterActionGoingHome);
            }
        }
        break;
    case HunterActionShooting:
        shot_frame = w->wait_ticks;
        if (w->wait_ticks == SoundTick) {
            if (*c->palette == 0) c->play_sound(c->user_data, *c->current_walker, 0x10, 2);
            if (*c->palette == 1) c->play_sound(c->user_data, *c->current_walker, 0xe, 2);
            if (*c->palette == 2) c->play_sound(c->user_data, *c->current_walker, 0xf, 2);
            w = hunter(c);
            c->create_projectile(c->user_data, *c->current_walker, w->x, w->y, w->destination_x,
                w->destination_y, ArrowProjectile);
        }
        if (shot_frame >= ShotFrames) shot_frame = 0;
        w = hunter(c);
        if (++w->wait_ticks > ShootTicks) w->action_state = HunterActionSearching;
        break;
    case HunterActionToCarcass:
        c->move_ticks(c->user_data, id, speed);
        w = hunter(c);
        if (w->direction == Arrived) {
            PharaohWalkerQueryRecord *p = &c->walkers[w->hunter_prey_id];
            if (w->hunter_prey_id != 0 && p->grid_offset == w->grid_offset && p->state != WalkerStateUnused &&
                p->action_state == HunterActionReturning) {
                p->state = WalkerStateDead;
                w->action_state = HunterActionPacking;
                w->wait_ticks = 0;
            } else {
                w->action_state = HunterActionSearching;
                w->wait_ticks = RetryTicks;
            }
        } else if (w->direction == Blocked) {
            c->remove_route(c->user_data, *c->current_walker);
            w = hunter(c);
            w->action_state = HunterActionSearching;
            w->wait_ticks = 0;
        } else if (w->direction == Lost) {
            w->state = WalkerStateDead;
        }
        break;
    case HunterActionPacking:
        limit = *c->palette ? PackTicks : 0;
        if (++w->wait_ticks > limit) {
            hunter_go_home(c, w, HunterActionReturning);
            c->remove_route(c->user_data, *c->current_walker);
        }
        break;
    case HunterActionReturning:
        c->move_ticks(c->user_data, id, speed);
        w = hunter(c);
        if (w->direction == Arrived) {
            w->state = WalkerStateDead;
            c->buildings[w->building_id].storage_link_amount += CarcassAmount;
        } else {
            hunter_route_end(c, w);
        }
        break;
    case HunterActionGoingHome:
        c->move_ticks(c->user_data, id, speed);
        if (wrapped) {
            w = hunter(c);
            prey = c->find_prey(c->user_data, w->x, w->y, HomeSearchRange);
            if (prey) hunter_chase(c, prey);
        }
        w = hunter(c);
        if (w->direction == Arrived) {
            c->remove_route(c->user_data, *c->current_walker);
            w = hunter(c);
            w->state = WalkerStateDead;
            w->wait_ticks = 0;
        } else {
            hunter_route_end(c, w);
        }
        break;
    case WalkerActionWaitingForFerry:
        w->animation_frame = 0;
        if (++w->wait_ticks > FerryWaitTicks) {
            w->wait_ticks = 0;
            if (!(uint8_t)c->queued_for_ferry(c->user_data, *c->current_walker))
                hunter(c)->action_state = HunterActionSearching;
        }
        break;
    case WalkerActionOnFerry: w->is_ghost = 1; break;
    default: w->action_state = HunterActionSearching; break;
    }
    hunter_image(c, shot_frame);
}
