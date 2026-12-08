#include "pharaoh/walker/tower_sentry_live.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,type)==0x0A &&
    offsetof(PharaohWalkerQueryRecord,previous_direction)==0x12 &&
    offsetof(PharaohWalkerQueryRecord,reserved_013)==0x13 &&
    offsetof(PharaohWalkerQueryRecord,grid_offset)==0x20 &&
    offsetof(PharaohWalkerQueryRecord,destination_x)==0x24 &&
    offsetof(PharaohWalkerQueryRecord,source_x)==0x2C &&
    offsetof(PharaohWalkerQueryRecord,criminal_target_id)==0x5E &&
    offsetof(PharaohWalkerQueryRecord,combat_delay)==0x6A, "tower sentry walker fields");
_Static_assert(offsetof(PharaohBuildingTypeRecord,subtype)==0x12 &&
    offsetof(PharaohBuildingTypeRecord,walker_id)==0x2A &&
    sizeof(PharaohWalkerTypeProperties)==56, "tower sentry building fields");

enum {
    PlayerStride = 0x49D8, PlayerSecurityBreach = 0x4544, PlayerAlert = 0x4594,
    PlayerSentryAlarms = 0x4728, BlockedTerrain = 0x10004, BuildingInUse = 1,
    WalkerStateDead = 2, RoamLength = 800, AnimationFrames = 12, Directions = 8,
    TerrainUsageAny = 0, TerrainUsageWalls = 2, SecurityBreachTicks = 10,
    ActionDying = 4, ActionFighting = 5, ActionGoingToPost = 8, ActionReturning = 9,
    ActionAtRest = 10, ActionGoingToAlert = 11, DirectionArrived = 8,
    DirectionReroute = 9, DirectionLost = 10, DirectionFighting = 11,
    FightImages = 0xC0, DeathImages = 0xF0, AlertImages = 0x60
};

static int lost_or_arrived(int32_t direction)
{
    return direction == DirectionArrived || direction == DirectionReroute ||
        direction == DirectionLost;
}

void pharaoh_walker_tower_sentry_action_live(const PharaohTowerSentryLive *c)
{
    int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    const PharaohBuildingTypeRecord *b;
    int32_t speed, direction, image;
    if ((c->terrain[w->grid_offset] & BlockedTerrain) == BlockedTerrain) {
        c->set_dead(c->user_data, id);
        return;
    }
    speed = c->properties[w->type].speed;
    w->terrain_usage = TerrainUsageAny;
    w->use_cross_country = 0;
    w->max_roam_length = RoamLength;
    b = &c->buildings[w->building_id];
    if (b->state != BuildingInUse || b->walker_id != id) w->state = WalkerStateDead;
    w->animation_frame = (uint8_t)(w->animation_frame + 1);
    if (w->animation_frame >= AnimationFrames) w->animation_frame = 0;
    switch (w->action_state) {
    case ActionFighting:
        c->melee(c->user_data, id);
        break;
    case ActionDying:
        c->wait(c->user_data, id);
        break;
    case ActionGoingToAlert: {
        uint8_t *player = c->players + *c->current_player * PlayerStride;
        w->terrain_usage = TerrainUsageWalls;
        *(int32_t *)(void *)(player + PlayerSecurityBreach) = SecurityBreachTicks;
        ++*(int32_t *)(void *)(player + PlayerSentryAlarms);
        c->move(c->user_data, id, speed);
        w = &c->walkers[*c->current_walker];
        if (lost_or_arrived((int8_t)w->direction)) w->action_state = ActionAtRest;
        break;
    }
    case ActionAtRest:
        w->animation_frame = 0;
        w->wait_ticks = (int16_t)(w->wait_ticks + 1);
        if (w->wait_ticks > (id & 3) + 10) {
            int32_t post = b->subtype;
            const uint8_t *player = c->players + *c->current_player * PlayerStride;
            w->wait_ticks = 0;
            if (*(const int32_t *)(const void *)(player + PlayerAlert) != 0) {
                w->action_state = ActionGoingToAlert;
                w->destination_x = c->alert_point[0];
                w->destination_y = c->alert_point[1];
                w->criminal_target_id = c->alert_point[2];
            } else if (c->find_free_tile(c->user_data, c->buildings[post].x,
                           c->buildings[post].y, c->buildings[post].size) != 0) {
                w = &c->walkers[*c->current_walker];
                w->action_state = ActionGoingToPost;
                w->destination_x = (int16_t)*c->free_tile_x;
                w->destination_y = (int16_t)*c->free_tile_y;
            }
            c->detach(c->user_data, *c->current_walker);
        }
        break;
    case ActionGoingToPost:
        c->move(c->user_data, id, speed);
        w = &c->walkers[*c->current_walker];
        if (w->direction == DirectionReroute || w->direction == DirectionLost) {
            w->state = WalkerStateDead;
        } else if (w->direction == DirectionArrived) {
            w->action_state = ActionReturning;
            w->destination_x = w->source_x;
            w->destination_y = w->source_y;
        }
        break;
    case ActionReturning:
        c->move(c->user_data, id, speed);
        w = &c->walkers[*c->current_walker];
        if (lost_or_arrived((int8_t)w->direction)) w->state = WalkerStateDead;
        break;
    default:
        w->action_state = ActionAtRest;
        break;
    }
    w = &c->walkers[*c->current_walker];
    if (w->action_state == ActionFighting || w->direction == DirectionFighting)
        direction = (int8_t)w->reserved_013;
    else if ((int8_t)w->direction >= Directions)
        direction = (int8_t)w->previous_direction;
    else
        direction = (int8_t)w->direction;
    direction -= *c->orientation;
    if (direction < 0) direction += Directions;
    *c->image_direction = direction;
    if (w->action_state == ActionFighting) {
        image = direction + FightImages;
        if (w->combat_delay >= AnimationFrames) image += (w->combat_delay - AnimationFrames) / 2 * 8;
    } else if (w->action_state == ActionDying) {
        image = c->corpse_offsets[w->wait_ticks / 2] + DeathImages;
    } else if (w->direction == DirectionFighting) {
        image = direction + (w->animation_frame >> 1) * 8 + FightImages;
    } else if (w->action_state == ActionGoingToAlert) {
        image = direction + w->animation_frame * 8 + AlertImages;
    } else {
        image = direction + w->animation_frame * 8;
    }
    w->image_id = image + *c->sentry_image;
}
