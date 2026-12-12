#include "pharaoh/walker/route_direction_live.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/map/terrain_queries.h"
void pharaoh_walker_update_route_direction(const PharaohWalkerRouteDirectionContext *c,int32_t walker_id)
{
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    const int16_t slot = w->slot_link_id;
    if (slot <= 0) {
        const uint8_t d = (uint8_t)pharaoh_map_general_direction(w->x,w->y,w->destination_x,w->destination_y);
        w->direction = d;
        if (d != 8) w->direction = WalkerDirectionLost;
        return;
    }
    const int16_t progress = w->route_progress;
    if (progress >= w->route_length) {
        pharaoh_walker_detach_slot_link(c->walkers,c->slot_walkers,walker_id);
        w->direction = WalkerDirectionArrived;
        return;
    }
    w->direction = c->route_bytes[(int32_t)slot * 500 + progress];
}
