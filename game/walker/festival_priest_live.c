#include "pharaoh/walker/festival_priest_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,festival_wait_ticks)==0x164 && offsetof(PharaohWalkerQueryRecord,counting_action_00b)==0x0b &&
    offsetof(PharaohBuildingTypeRecord,building_type)==0x10,"festival priest fields");

enum { PriestFrames = 12, PriestDanceTicks = 10, WalkerStateDead = 2 };

static void priest_image_group(const PharaohFestivalPriestLive *c, int32_t home, int32_t *group, uint8_t *appearance)
{
    int32_t type = c->buildings[home].building_type;
    *group = 0xee; *appearance = 0x28;
    if (type >= 24 && type <= 29) return;
    switch (type) {
    case 30: case 34: *group = 0xe6; *appearance = 0x10; return;
    case 31: case 32: case 36: *group = 0xa9; *appearance = 0x0f; return;
    case 33: case 35: *group = 0xa7; *appearance = 0x11; return;
    case 51: case 53: *group = 0x60; *appearance = 0x1d; return;
    case 226: *group = 0x2a7; *appearance = 0x69; return;
    case 60: case 61: case 62: case 63: case 64: case 65: case 66: case 67: case 68: case 69:
    case 151: case 156:
        *appearance = 0x1b;
        switch ((uint32_t)c->temple_god(c->user_data, home)) {
        case 0: *group = 0xec; return;
        case 1: *group = 0xf9; return;
        case 3: *group = 0xe8; return;
        case 4: *group = 0xf7; return;
        default: *group = 0xe2; return;
        }
    default: return;
    }
}

void pharaoh_walker_festival_priest_action_live(const PharaohFestivalPriestLive *c)
{
    int32_t id = *c->current_walker, home, speed, group, direction;
    uint8_t appearance;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    speed = c->walker_type_speeds[w->type * 14];
    w->use_cross_country = 0;
    w->max_roam_length = 0x180;
    home = w->building_id;
    if (++w->animation_frame >= PriestFrames) w->animation_frame = 0;
    switch (w->action_state) {
    case FestivalPriestActionCreated:
        w->terrain_usage = 1;
        w->festival_wait_ticks = PriestDanceTicks;
        w->destination_x = (int16_t)(*c->festival_x + 2);
        w->destination_y = (int16_t)(*c->festival_y + 2);
        w->action_state = FestivalPriestActionMoving;
        break;
    case FestivalPriestActionGoingToSquare: {
        int32_t x, y;
        w->terrain_usage = 0;
        if (*c->festival_x == -1 || *c->festival_y == -1) {
            w->state = WalkerStateDead;
            w->image_id = 0;
            return;
        }
        do {
            x = (int32_t)(pharaoh_crt_random_next(c->crt_random) * 5) / 32768 + *c->festival_x;
            y = (int32_t)(pharaoh_crt_random_next(c->crt_random) * 5) / 32768 + *c->festival_y;
            w = &c->walkers[*c->current_walker];
        } while (x == w->x && y == w->y);
        w->destination_x = (int16_t)x;
        w->destination_y = (int16_t)y;
        w->action_state = FestivalPriestActionMoving;
        break;
    }
    case FestivalPriestActionMoving:
        c->move_ticks(c->user_data, id, speed);
        w = &c->walkers[*c->current_walker];
        if (w->direction == WalkerDirectionArrived) {
            w->direction = w->previous_direction;
            w->action_state = FestivalPriestActionDancing;
        } else if (w->direction == WalkerDirectionLost) {
            w->state = WalkerStateDead;
        } else if (w->direction == WalkerDirectionReroute) {
            c->remove_route(c->user_data, *c->current_walker);
            w = &c->walkers[*c->current_walker];
            w->direction = w->previous_direction;
            w->action_state = FestivalPriestActionDancing;
            w->festival_wait_ticks = 0;
        }
        break;
    case FestivalPriestActionDancing:
        if (--w->festival_wait_ticks <= 0) w->state = WalkerStateDead;
        else w->action_state = FestivalPriestActionGoingToSquare;
        break;
    default:
        w->action_state = FestivalPriestActionGoingToSquare;
        w->terrain_usage = 1;
        break;
    }
    priest_image_group(c, home, &group, &appearance);
    w = &c->walkers[*c->current_walker];
    w->counting_action_00b = appearance;
    direction = (int8_t)w->direction - *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) *c->image_direction = direction + 8;
    w->image_id = c->image_groups[group * 2] + w->animation_frame * 8 + *c->image_direction;
}
