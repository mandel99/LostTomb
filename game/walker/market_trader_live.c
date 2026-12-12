#include "pharaoh/walker/market_trader_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,roam_length)==0x44 &&
    offsetof(PharaohWalkerQueryRecord,max_roam_length)==0x42 &&
    offsetof(PharaohWalkerQueryRecord,building_id)==0x5A, "market trader walker fields");
_Static_assert(offsetof(PharaohBuildingTypeRecord,walker_id)==0x2A &&
    offsetof(PharaohBuildingTypeRecord,runtime_value_b4)==0xB4, "market trader building fields");

enum { TerrainUsageRoads = 1, RoamLength = 384, BuildingInUse = 1, WalkerStateDead = 2,
    AnimationFrames = 12, Directions = 8,
    EmptyReturnLength = 96 };

void pharaoh_walker_market_trader_action_live(const PharaohMarketTraderLive *c)
{
    int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    const int32_t market = w->building_id;
    const PharaohBuildingTypeRecord *b = &c->buildings[market];
    int32_t direction;
    w->terrain_usage = TerrainUsageRoads;
    w->use_cross_country = 0;
    w->max_roam_length = RoamLength;
    if (b->state != BuildingInUse) w->state = WalkerStateDead;
    if (b->walker_id != id && b->runtime_value_b4 != id) w->state = WalkerStateDead;
    w->animation_frame = (uint8_t)(w->animation_frame + 1);
    if (w->animation_frame >= AnimationFrames) w->animation_frame = 0;
    if (w->action_state == ServiceRoamerActionRoaming) {
        const int32_t stock = c->food_stock(c->user_data, market) +
            c->goods_stock(c->user_data, market);
        w = &c->walkers[*c->current_walker];
        /* Nothing left to sell: head back once 96 roaming steps are done. */
        if (w->roam_length >= EmptyReturnLength && stock <= 0)
            w->roam_length = w->max_roam_length;
    }
    c->roam(c->user_data);
    w = &c->walkers[*c->current_walker];
    direction = (int8_t)w->direction - *c->orientation;
    if (direction < 0) direction += Directions;
    *c->image_direction = direction;
    if (w->action_state == WalkerActionDying)
        w->image_id = c->corpse_offsets[w->wait_ticks / 2] + *c->corpse_image;
    else
        w->image_id = *c->walk_image + w->animation_frame * 8 + direction;
}
