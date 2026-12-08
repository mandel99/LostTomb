#include "pharaoh/walker/fishing_boat_live.h"
#include <stddef.h>
#include <string.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,building_id)==0x5a && offsetof(PharaohWalkerQueryRecord,is_boat)==0x76 &&
    offsetof(PharaohWalkerQueryRecord,high_layer_077)==0x77 && offsetof(PharaohWalkerQueryRecord,source_x)==0x2c &&
    offsetof(PharaohWalkerQueryRecord,hit_points)==0x128 && offsetof(PharaohBuildingTypeRecord,runtime_value_b4)==0xb4 &&
    offsetof(PharaohBuildingTypeRecord,num_workers)==0x40 && offsetof(PharaohBuildingTypeRecord,reserved_32)==0x32,
    "fishing boat layout");

enum { BuildingInUse = 1, Sunk = 4, Wait = 8, Sail = 9, Fish = 10, ToWharf = 11, Unload = 12, Return = 13,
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
    int16_t value;
    memcpy(&value, (const uint8_t *)b + 0x64, sizeof value);
    return value;
}

static void sink(PharaohWalkerQueryRecord *w)
{
    if (w->action_state != Sunk) w->wait_ticks = -1;
    w->action_state = Sunk;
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
            w->action_state = Fish;
            w->wait_ticks = 0;
        }
    } else if (w->direction == RouteFinished || w->direction == RouteLost) {
        if (w->hit_points > 0) --w->hit_points;
        w->action_state = Unload;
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
    w->action_state = Sail;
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
    if (w->action_state == Fish) *c->image_direction = dir -= 2;
    if (dir < 0) *c->image_direction = dir += 8;
    switch (w->action_state) {
    case Sunk:
        if (w->wait_ticks < 33) {
            w->image_id = c->image_groups[SinkGroup][0] + w->wait_ticks / 3 + dir / 8;
        } else {
            frame = w->wait_ticks - 33;
            if (frame >= 23) frame = 22;
            w->image_id = c->image_groups[WreckGroup][0] + frame;
        }
        break;
    case Sail: case ToWharf: case Return:
        w->image_id = c->image_groups[SailGroup][0] + w->animation_frame / 3 * 8 + dir;
        break;
    case Fish:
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

    speed = c->walker_type_stats[w->type * 14 + 7];
    wharf_id = w->building_id;
    wharf = &c->buildings[wharf_id];
    if (wharf->state != BuildingInUse) sink(w);
    if (w->hit_points <= 0) sink(w);
    if (w->action_state != Wait && w->action_state != Sunk && wharf->runtime_value_b4 != id) {
        found = c->find_wharf(c->user_data, id);
        if (found != 0) {
            c->buildings[found].runtime_value_b4 = (int16_t)*c->current_walker;
            w = current(c);
            w->building_id = (int16_t)found;
            w->action_state = ToWharf;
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
    case Wait:
        if (++w->wait_ticks < 50) break;
        w->wait_ticks = 0;
        if (w->building_id == 0) break;
        w->action_state = ToWharf;
        c->buildings[w->building_id].runtime_value_b4 = (int16_t)id;
        head_to_wharf(c, &c->buildings[wharf_id]);
        break;
    case Sail:
        sail(c, speed);
        break;
    case Fish:
        if (++w->wait_ticks < 200) break;
        w->wait_ticks = 0;
        w->action_state = Return;
        w->destination_x = w->source_x;
        w->destination_y = w->source_y;
        c->detach_slot(c->user_data, id);
        break;
    case ToWharf:
        c->move(c->user_data, id, speed);
        w = current(c);
        w->high_layer_077 = 0;
        if (w->direction == RouteReached) {
            w->action_state = Unload;
            w->wait_ticks = 0;
        } else route_end(c, w);
        break;
    case Unload:
        unload(c, w, &c->buildings[wharf_id]);
        break;
    case Return:
        c->move(c->user_data, id, speed);
        w = current(c);
        w->high_layer_077 = 0;
        if (w->direction == RouteReached) {
            int16_t count;
            w->action_state = Unload;
            w->wait_ticks = 0;
            wharf = &c->buildings[wharf_id];
            wharf->reserved_32[0] = 1;
            count = (int16_t)(catches(wharf) + 1);
            memcpy((uint8_t *)wharf + 0x64, &count, sizeof count);
        } else route_end(c, w);
        break;
    case Sunk:
        break;
    default:
        w->action_state = Wait;
        break;
    }
    w = current(c);
    if (w->action_state == Sunk) c->corpse_tick(c->user_data, *c->current_walker);
    image(c, current(c));
}
