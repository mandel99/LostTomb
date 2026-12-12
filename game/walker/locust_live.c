#include "pharaoh/walker/locust_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,terrain_usage)==0x72 && offsetof(PharaohWalkerQueryRecord,is_ghost)==0x65 &&
    offsetof(PharaohWalkerQueryRecord,cart_image_id)==0x180 && offsetof(PharaohWalkerQueryRecord,slot_link_id)==0x3a &&
    offsetof(PharaohWalkerQueryRecord,related_building_id_5c)==0x5c && offsetof(PharaohBuildingTypeRecord,farm_progress)==0x54 &&
    offsetof(PharaohBuildingTypeRecord,immigrant_walker_id)==0x2e && offsetof(PharaohBuildingTypeRecord,distance_from_entry)==0x20,
    "locust walker layout");

enum { WalkerDead = 2, BuildingInUse = 1, RouteReached = 8, RouteFinished = 9, RouteLost = 10,
    SwarmGroup = 689, EatGroup = 691 /* 0x00F5713C, 0x00F5714C */ };

static PharaohWalkerQueryRecord *current(const PharaohLocustLive *c)
{
    return &c->walkers[*c->current_walker];
}

static void travel(const PharaohLocustLive *c, PharaohBuildingTypeRecord *farm, int32_t speed)
{
    PharaohWalkerQueryRecord *w = current(c);

    w->is_ghost = 0;
    c->move(c->user_data, *c->current_walker, speed);
    w = current(c);
    if (w->direction == RouteFinished) {
        w->action_state = LocustActionApproach;
        w->wait_ticks = 1;
        c->detach_slot(c->user_data, *c->current_walker);
    } else if (w->direction == RouteLost) {
        farm->immigrant_walker_id = 0;
        farm->distance_from_entry = 0;
        w->state = WalkerDead;
    } else if (w->direction == RouteReached) {
        w->action_state = LocustActionEat;
        w->destination_x = farm->x;
        w->destination_y = farm->y;
    }
}

static void eat(const PharaohLocustLive *c, PharaohWalkerQueryRecord *w, PharaohBuildingTypeRecord *farm)
{
    int32_t countdown = *c->locust_countdown, width, r;

    if (farm->farm_progress > countdown - 1000) farm->farm_progress = (int16_t)(countdown - 1000);
    if (farm->farm_progress < 0) farm->farm_progress = 0;
    if (countdown > 1000) return;
    w->action_state = LocustActionLeave;
    pharaoh_random_generator_advance(&c->random);
    width = *c->map_width;
    r = (int32_t)c->random.values->random_1_15_bit % (width / 4);
    w->destination_x = (int16_t)(width * 3 / 8 - r + 2);
    w->destination_y = (int16_t)(width * 7 / 8 - r - 2);
    w->roam_length = 0;
}

void pharaoh_walker_locust_action_live(const PharaohLocustLive *c)
{
    PharaohWalkerQueryRecord *w = current(c);
    PharaohBuildingTypeRecord *farm;
    int32_t speed;

    w->terrain_usage = 11;
    w->cart_image_id = 0;
    speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    farm = &c->buildings[w->related_building_id_5c];
    if (farm->state != BuildingInUse) {
        w->state = WalkerDead;
        return;
    }
    if (++w->animation_frame >= 6) w->animation_frame = 0;
    switch (w->action_state) {
    case WalkerActionDying:
        c->corpse_tick(c->user_data, *c->current_walker);
        break;
    case LocustActionApproach:
        w->is_ghost = 1;
        w->animation_frame = 0;
        if (--w->wait_ticks > 0) break;
        c->route_start(c->user_data, *c->current_walker);
        w = current(c);
        if (w->slot_link_id <= 0) w->state = WalkerDead;
        else w->action_state = LocustActionTravel;
        break;
    case LocustActionTravel:
        travel(c, farm, speed);
        break;
    case LocustActionEat:
        eat(c, w, farm);
        break;
    case LocustActionLeave:
        w->is_ghost = 0;
        c->move(c->user_data, *c->current_walker, speed);
        w = current(c);
        if (w->direction == RouteFinished || w->direction == RouteLost || w->direction == RouteReached)
            w->state = WalkerDead;
        break;
    default:
        w->action_state = LocustActionApproach;
        break;
    }
    w = current(c);
    w->image_id = c->image_groups[w->action_state == LocustActionEat ? EatGroup : SwarmGroup][0] + w->animation_frame;
}
