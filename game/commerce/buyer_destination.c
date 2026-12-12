#include "pharaoh/commerce/buyer_destination.h"
#include "pharaoh/walker/walker_action_ids.h"
/* 0x00495C10 */
uint32_t pharaoh_buyer_set_destination(const PharaohBuyerDestinationContext *c,int32_t walker,int32_t building)
{
    PharaohWalkerQueryRecord *w=&c->walkers[walker];
    const PharaohBuildingTypeRecord *b=&c->buildings[building];
    w->action_state=MarketBuyerActionToSource;
    w->entertainment_building_id=(int16_t)building; /* native +0x5e */
    w->direction=0;
    if(pharaoh_map_has_road_access(c->road,b->x,b->y,b->size) ||
       pharaoh_map_has_road_access(c->road,b->x,b->y,3)) {
        w->destination_x=(int16_t)c->road->result_x;
        w->destination_y=(int16_t)c->road->result_y;
    } else {
        w->action_state=MarketBuyerActionReturnHome;
        w->destination_x=w->source_x;
        w->destination_y=w->source_y;
    }
    return 0; /* full EAX is zero on every native branch */
}
