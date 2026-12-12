#include "pharaoh/walker/fishing_boat_live.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include <stddef.h>
#include <string.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,building_id)==0x5a && offsetof(PharaohWalkerQueryRecord,is_boat)==0x76 &&
    offsetof(PharaohWalkerQueryRecord,high_layer_077)==0x77 && offsetof(PharaohWalkerQueryRecord,source_x)==0x2c &&
    offsetof(PharaohWalkerQueryRecord,hit_points)==0x128 && offsetof(PharaohBuildingTypeRecord,runtime_value_b4)==0xb4 &&
    offsetof(PharaohBuildingTypeRecord,num_workers)==0x40 && offsetof(PharaohBuildingTypeRecord,walker_spawn_delay)==0x32,
    "fishing boat layout");

enum { BuildingInUse = 1,
    RouteReached = 8, RouteFinished = 9, RouteLost = 10,
    SailGroup = 173, FishGroup = 174, SinkGroup = 175, IdleGroup = 176, WreckGroup = 588
    /* 0x00F5611C, 0x00F56124, 0x00F5612C, 0x00F56134, 0x00F56E14 */ };

static PharaohWalkerQueryRecord *current(const PharaohFishingBoatLive *c)
{
    return &c->walkers[*c->current_walker];
}

/* The wharf WORD +0x64 counts the catches waiting to be unloaded. */
static int16_t catches(const PharaohBuildingTypeRecord *b)
{
    return b->wharf_catches;
}

static void sink(PharaohWalkerQueryRecord *w)
{
    if (w->action_state != WalkerActionDying) w->wait_ticks = -1;
    w->action_state = WalkerActionDying;
}

static void head_to_wharf(const PharaohFishingBoatLive *c, const PharaohBuildingTypeRecord *wharf)
{
    PharaohWalkerQueryRecord *w;

    c->water_tile_next_to(c->user_data, wharf->x, wharf->y, wharf->size);
    w = current(c);
    w->destination_x = w->source_x = (int16_t)*c->result_x;
    w->destination_y = w->source_y = (int16_t)*c->result_y;
    c->detach_slot(c->user_data, *c->current_walker);
}

static void route_end(const PharaohFishingBoatLive *c, PharaohWalkerQueryRecord *w)
{
    if (w->direction == RouteFinished) c->detach_slot(c->user_data, *c->current_walker);
    else if (w->direction == RouteLost) sink(w);
}

static void sail(const PharaohFishingBoatLive *c, int32_t speed)
{
    PharaohWalkerQueryRecord *w;

    c->move(c->user_data, *c->current_walker, speed);
    w = current(c);
    w->high_layer_077 = 0;
    if (w->direction == RouteReached) {
        if (c->space_blocked(c->user_data, *c->current_walker) == 0) {
            c->detach_slot(c->user_data, *c->current_walker);
            w = current(c);
            w->destination_x = (int16_t)*c->result_x;
            w->destination_y = (int16_t)*c->result_y;
            w->direction = w->previous_direction;
        } else {
            w = current(c);
            w->action_state = FishingBoatActionFishing;
            w->wait_ticks = 0;
        }
    } else if (w->direction == RouteFinished || w->direction == RouteLost) {
        if (w->hit_points > 0) --w->hit_points;
        w->action_state = FishingBoatActionUnloading;
        w->destination_x = w->source_x;
        w->destination_y = w->source_y;
    }
}

static void unload(const PharaohFishingBoatLive *c, PharaohWalkerQueryRecord *w, const PharaohBuildingTypeRecord *wharf)
{
    int32_t percent = c->scale_to_percent(c->user_data, wharf->num_workers,
        c->labor_models[wharf->building_type * 10]);
    int32_t limit = (102 - percent) * 5;

    if (catches(wharf) > 0) percent = 0;
    if (*c->sweep_countdown != 0 || percent <= 0) return;
    if (++w->wait_ticks < limit) return;
    w->wait_ticks = 0;
    if (c->find_fishing_point(c->user_data, *c->current_walker) == 0) return;
    w = current(c);
    w->action_state = FishingBoatActionSailing;
    w->destination_x = (int16_t)*c->result_x;
    w->destination_y = (int16_t)*c->result_y;
    c->detach_slot(c->user_data, *c->current_walker);
}

static void image(const PharaohFishingBoatLive *c, PharaohWalkerQueryRecord *w)
{
    int32_t dir = (int8_t)w->direction < 8 ? (int8_t)w->direction : (int8_t)w->previous_direction;
    int32_t frame;

    dir -= *c->orientation;
    *c->image_direction = dir;
    if (w->action_state == FishingBoatActionFishing) *c->image_direction = dir -= 2;
    if (dir < 0) *c->image_direction = dir += 8;
    switch (w->action_state) {
    case WalkerActionDying:
        if (w->wait_ticks < 33) {
            w->image_id = c->image_groups[SinkGroup][0] + w->wait_ticks / 3 + dir / 8;
        } else {
            frame = w->wait_ticks - 33;
            if (frame >= 23) frame = 22;
            w->image_id = c->image_groups[WreckGroup][0] + frame;
        }
        break;
    case FishingBoatActionSailing: case FishingBoatActionToWharf: case FishingBoatActionReturning:
        w->image_id = c->image_groups[SailGroup][0] + w->animation_frame / 3 * 8 + dir;
        break;
    case FishingBoatActionFishing:
        w->image_id = c->image_groups[FishGroup][0] + w->wait_ticks % 9 * 8 + dir;
        break;
    default:
        w->image_id = c->image_groups[IdleGroup][0] + dir;
        break;
    }
}

void pharaoh_walker_fishing_boat_action_live(const PharaohFishingBoatLive *c)
{
    int32_t id = *c->current_walker, speed, wharf_id, found;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    PharaohBuildingTypeRecord *wharf;

    speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    wharf_id = w->building_id;
    wharf = &c->buildings[wharf_id];
    if (wharf->state != BuildingInUse) sink(w);
    if (w->hit_points <= 0) sink(w);
    if (w->action_state != FishingBoatActionWaiting && w->action_state != WalkerActionDying && wharf->runtime_value_b4 != id) {
        found = c->find_wharf(c->user_data, id);
        if (found != 0) {
            c->buildings[found].runtime_value_b4 = (int16_t)*c->current_walker;
            w = current(c);
            w->building_id = (int16_t)found;
            w->action_state = FishingBoatActionToWharf;
            wharf_id = found;
            head_to_wharf(c, &c->buildings[found]);
        } else {
            sink(current(c));
        }
        id = *c->current_walker;
    }
    w = &c->walkers[id];
    w->is_ghost = 0;
    w->is_boat = 1;
    if (++w->animation_frame >= 12) w->animation_frame = 0;
    w->cart_image_id = 0;
    switch (w->action_state) {
    case FishingBoatActionWaiting:
        if (++w->wait_ticks < 50) break;
        w->wait_ticks = 0;
        if (w->building_id == 0) break;
        w->action_state = FishingBoatActionToWharf;
        c->buildings[w->building_id].runtime_value_b4 = (int16_t)id;
        head_to_wharf(c, &c->buildings[wharf_id]);
        break;
    case FishingBoatActionSailing:
        sail(c, speed);
        break;
    case FishingBoatActionFishing:
        if (++w->wait_ticks < 200) break;
        w->wait_ticks = 0;
        w->action_state = FishingBoatActionReturning;
        w->destination_x = w->source_x;
        w->destination_y = w->source_y;
        c->detach_slot(c->user_data, id);
        break;
    case FishingBoatActionToWharf:
        c->move(c->user_data, id, speed);
        w = current(c);
        w->high_layer_077 = 0;
        if (w->direction == RouteReached) {
            w->action_state = FishingBoatActionUnloading;
            w->wait_ticks = 0;
        } else route_end(c, w);
        break;
    case FishingBoatActionUnloading:
        unload(c, w, &c->buildings[wharf_id]);
        break;
    case FishingBoatActionReturning:
        c->move(c->user_data, id, speed);
        w = current(c);
        w->high_layer_077 = 0;
        if (w->direction == RouteReached) {
            int16_t count;
            w->action_state = FishingBoatActionUnloading;
            w->wait_ticks = 0;
            wharf = &c->buildings[wharf_id];
            wharf->walker_spawn_delay = 1;
            count = (int16_t)(catches(wharf) + 1);
            wharf->wharf_catches = count;
        } else route_end(c, w);
        break;
    case WalkerActionDying:
        break;
    default:
        w->action_state = FishingBoatActionWaiting;
        break;
    }
    w = current(c);
    if (w->action_state == WalkerActionDying) c->corpse_tick(c->user_data, *c->current_walker);
    image(c, current(c));
}
