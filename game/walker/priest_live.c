#include "pharaoh/walker/priest_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include <stddef.h>
#include <string.h>

enum { TerrainUsageRoads = 1, RoamLength = 384, BuildingInUse = 1, WalkerStateDead = 2,
    AnimationFrames = 12,
    Directions = 8, TempleBlockedOffset = 0x4A };

/* Walk and corpse image groups per god index (jump table 0x00494190). */
static const int16_t priest_groups[5][2] = {
    {0xEC, 0xED}, {0xF9, 0xFA}, {0xE2, 0xE3}, {0xE8, 0xE9}, {0xF7, 0xF8}};

void pharaoh_walker_priest_action_live(const PharaohPriestLive *c)
{
    int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    const int32_t temple = w->building_id;
    const PharaohBuildingTypeRecord *b = &c->buildings[temple];
    int16_t blocked;
    int32_t direction, god, walk, corpse;
    w->terrain_usage = TerrainUsageRoads;
    w->use_cross_country = 0;
    w->max_roam_length = RoamLength;
    memcpy(&blocked, (const uint8_t *)b + TempleBlockedOffset, sizeof blocked);
    if (b->state != BuildingInUse || blocked != 0 || b->walker_id != id) {
        w->state = WalkerStateDead;
        return;
    }
    w->animation_frame = (uint8_t)(w->animation_frame + 1);
    if (w->animation_frame >= AnimationFrames) w->animation_frame = 0;
    if (w->action_state == ServiceRoamerActionStarting) {
        w->action_state = ServiceRoamerActionRoaming;
    } else {
        c->roam(c->user_data);
        id = *c->current_walker;
    }
    w = &c->walkers[id];
    direction = (int8_t)w->direction - *c->orientation;
    if (direction < 0) direction += Directions;
    *c->image_direction = direction;
    god = c->god_index(c->user_data, temple);
    if ((uint32_t)god > 4) god = 0;
    walk = priest_groups[god][0];
    corpse = priest_groups[god][1];
    w = &c->walkers[*c->current_walker];
    if (w->action_state == WalkerActionDying)
        w->image_id = c->corpse_offsets[w->wait_ticks / 2] + c->image_groups[corpse * 2];
    else
        w->image_id = c->image_groups[walk * 2] + w->animation_frame * 8 + *c->image_direction;
}
