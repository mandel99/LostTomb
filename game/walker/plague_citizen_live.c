#include "pharaoh/walker/plague_citizen_live.h"
#include <stddef.h>
_Static_assert(sizeof(PharaohWalkerQueryRecord)==0x184 && offsetof(PharaohWalkerQueryRecord,max_roam_length)==0x42 &&
    offsetof(PharaohWalkerQueryRecord,cross_country_x)==0x4a && offsetof(PharaohWalkerQueryRecord,building_id)==0x5a &&
    offsetof(PharaohWalkerQueryRecord,is_ghost)==0x65 && offsetof(PharaohWalkerQueryRecord,terrain_usage)==0x72 &&
    offsetof(PharaohWalkerQueryRecord,cart_image_id)==0x180,"plague citizen walker fields");

enum { PlagueCitizenCreated = 8, PlagueCitizenGoingToRoad = 9, PlagueCitizenRoaming = 10,
    PlagueCitizenCorpse = 4, PlagueCitizenFrames = 12, PlagueCitizenRoadRadius = 2, WalkerStateDead = 2 };

static int32_t plague_home_has_road(const PharaohPlagueCitizenLive *c, int32_t home)
{
    const PharaohBuildingTypeRecord *b = &c->buildings[home];
    return c->road_within(c->user_data, b->x, b->y, b->size, PlagueCitizenRoadRadius);
}

void pharaoh_walker_plague_citizen_action_live(const PharaohPlagueCitizenLive *c)
{
    PharaohWalkerQueryRecord *w = &c->walkers[*c->current_walker];
    int32_t home, direction;
    w->cart_image_id = *c->shadow_image;
    w->terrain_usage = 1;
    w->use_cross_country = 0;
    w->max_roam_length = w->wait_ticks;
    home = w->building_id;
    if (++w->animation_frame >= PlagueCitizenFrames) w->animation_frame = 0;
    w->is_ghost = 0;
    if (w->action_state == PlagueCitizenCreated) {
        w->is_ghost = 1;
        w->animation_frame = 0;
        if (!plague_home_has_road(c, home)) {
            c->walkers[*c->current_walker].state = WalkerStateDead;
        } else {
            int32_t id = *c->current_walker;
            w = &c->walkers[id];
            w->action_state = PlagueCitizenGoingToRoad;
            w->destination_x = (int16_t)*c->result_x;
            w->destination_y = (int16_t)*c->result_y;
            c->set_cross_country(c->user_data, id, w->cross_country_x, w->cross_country_y,
                w->destination_x * 15, w->destination_y * 15, 0);
            c->walkers[*c->current_walker].roam_length = 0;
        }
    } else if (w->action_state == PlagueCitizenGoingToRoad) {
        w->use_cross_country = 1;
        w->is_ghost = 1;
        if (c->move_cross_country(c->user_data, *c->current_walker, 1) == 1) {
            int32_t id = *c->current_walker;
            w = &c->walkers[id];
            if (c->building_grid[w->grid_offset] == home) {
                w->state = WalkerStateDead;
            } else {
                w->action_state = PlagueCitizenRoaming;
                c->init_roaming(c->user_data, id);
                c->walkers[*c->current_walker].roam_length = 0;
            }
        }
    } else if (w->action_state == PlagueCitizenRoaming) {
        w->is_ghost = 0;
        ++w->roam_length;
        if (w->roam_length >= w->max_roam_length) {
            if (plague_home_has_road(c, home)) {
                c->walkers[*c->current_walker].state = WalkerStateDead;
                return;
            }
            c->walkers[*c->current_walker].state = WalkerStateDead;
        }
        c->roam_ticks(c->user_data, *c->current_walker, 1);
    }
    w = &c->walkers[*c->current_walker];
    direction = (int8_t)w->direction;
    if (direction >= 8) direction = (int8_t)w->previous_direction;
    direction -= *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) *c->image_direction = direction + 8;
    if (w->action_state == PlagueCitizenCorpse) {
        w->image_id = *c->death_image + c->corpse_offsets[w->wait_ticks / 2];
        return;
    }
    w->image_id = *c->citizen_image + w->animation_frame * 8 + *c->image_direction;
}
