#include "pharaoh/walker/noble_live.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,animation_frame)==0x01 &&
    offsetof(PharaohWalkerQueryRecord,use_cross_country)==0x0C &&
    offsetof(PharaohWalkerQueryRecord,direction)==0x11 &&
    offsetof(PharaohWalkerQueryRecord,wait_ticks)==0x36 &&
    offsetof(PharaohWalkerQueryRecord,action_state)==0x38 &&
    offsetof(PharaohWalkerQueryRecord,max_roam_length)==0x42 &&
    offsetof(PharaohWalkerQueryRecord,building_id)==0x5A &&
    offsetof(PharaohWalkerQueryRecord,terrain_usage)==0x72, "noble walker fields");

enum { TerrainUsageRoads = 1, RoamLength = 128, BuildingInUse = 1, WalkerStateDead = 2,
    AnimationFrames = 12, ActionDying = 4, Directions = 8 };

void pharaoh_walker_noble_action_live(const PharaohNobleLive *c)
{
    int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    int32_t direction;
    w->terrain_usage = TerrainUsageRoads;
    w->use_cross_country = 0;
    w->max_roam_length = RoamLength;
    if (c->buildings[w->building_id].state != BuildingInUse) w->state = WalkerStateDead;
    w->animation_frame = (uint8_t)(w->animation_frame + 1);
    if (w->animation_frame >= AnimationFrames) w->animation_frame = 0;
    c->roam(c->user_data);
    w = &c->walkers[*c->current_walker];
    direction = (int8_t)w->direction - *c->orientation;
    if (direction < 0) direction += Directions;
    *c->image_direction = direction;
    if (w->action_state == ActionDying)
        w->image_id = c->corpse_offsets[w->wait_ticks / 2] + *c->corpse_image;
    else
        w->image_id = *c->walk_image + w->animation_frame * 8 + direction;
}
