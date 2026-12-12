#include "pharaoh/walker/route_to_destination_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
#include <stddef.h>
_Static_assert(sizeof(PharaohWalkerQueryRecord)==0x184 && offsetof(PharaohWalkerQueryRecord,slot_link_id)==0x3a && offsetof(PharaohWalkerQueryRecord,is_boat)==0x76 && offsetof(PharaohWalkerQueryRecord,reserved_140)==0x140,"walker offsets");
static int32_t load_direction(const PharaohWalkerQueryRecord *w) {
    const uint8_t *p=w->reserved_140;
    return (int32_t)((uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24));
}
static uint32_t reachable(const PharaohRouteDestinationLive *c,const PharaohWalkerQueryRecord *w,PharaohDestinationReach f) {
    return f(c->user,w->x,w->y,w->destination_x,w->destination_y);
}
static int32_t land_path(const PharaohRouteDestinationLive *c,const PharaohWalkerQueryRecord *w,int32_t slot,int32_t directions) {
    return c->land_path(c->user,directions,slot,w->x,w->y,w->destination_x,w->destination_y);
}
void pharaoh_walker_route_to_destination_live(const PharaohRouteDestinationLive *c,int32_t id) {
    PharaohWalkerQueryRecord *w=&c->walkers[id];
    w->slot_link_id=0;w->route_progress=0;w->route_length=0;
    int32_t slot=id;
    if(!pharaoh_walker_route_get_first_available(c->walkers,id,c->route_owners,&slot))return;
    int32_t length;
    if(w->is_boat) {
        if(*c->suppress_flood==1)c->water_eight(c->user,*c->flood_x,*c->flood_y);
        else if(w->is_boat==2)c->water_eight(c->user,w->x,w->y);
        else pharaoh_water_routing_build_distance(c->water,w->x,w->y);
        if(w->is_boat==2) length=c->water_path(c->user,slot,w->x,w->y,w->destination_x,w->destination_y,1);
        else {
            length=0;
            if(w->type==WalkerTypeWarship && (w->action_state==WarshipActionMovingToAttack || w->transport_order_15c==9))
                length=c->directional_path(c->user,slot,w->x,w->y,w->destination_x,w->destination_y,load_direction(w));
            if(!length)length=c->water_path(c->user,slot,w->x,w->y,w->destination_x,w->destination_y,0);
        }
    } else {
        uint32_t found=0; int four=0;
        switch(w->terrain_usage) {
        case 2: found=pharaoh_map_routing_weighted_distances(c->animal,w->x,w->y,w->destination_x,w->destination_y,0,100000);if(!found)found=reachable(c,w,c->citizen);break;
        case 4: four=1;found=reachable(c,w,c->secondary_road);break;
        case 5: found=pharaoh_map_routing_animal_can_travel(c->animal,w->x,w->y,w->destination_x,w->destination_y);break;
        case 3: found=reachable(c,w,c->land_road);if(found)four=1;else found=reachable(c,w,c->land_extended_exclude_three);break;
        case 6: found=reachable(c,w,c->land_open_terrain);if(!found)found=reachable(c,w,c->land_extended);break;
        case 1: four=1;found=reachable(c,w,c->land_road);break;
        case 0: found=reachable(c,w,c->land_extended);break;
        case 9: found=pharaoh_legion_citizen_route_no_ferry(c->legion,w->x,w->y,w->destination_x,w->destination_y);break;
        case 10: found=reachable(c,w,c->land_cost_six);break;
        case 7: found=reachable(c,w,c->land_road_or_five);if(found)four=1;else found=reachable(c,w,c->land_exclude_three);break;
        case 11: found=reachable(c,w,c->unrestricted);break;
        default:return;
        }
        if(!found)return;
        length=four?land_path(c,w,slot,4):0;
        /* Native signed JG for 4-direction length, but nonzero test for final 8-direction length. */
        if(length<=0)length=land_path(c,w,slot,8);
    }
    if(length) {w->slot_link_id=(int16_t)slot;w->route_length=(int16_t)length;c->route_owners[slot]=(int16_t)id;}
}
