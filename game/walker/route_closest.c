#include "pharaoh/walker/route_closest.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
#include <string.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,slot_link_id)==0x3a &&
    offsetof(PharaohWalkerQueryRecord,terrain_usage)==0x72 &&
    offsetof(PharaohWalkerQueryRecord,is_boat)==0x76,"native route layout");
/* 0x004B28F0 */
int32_t pharaoh_walker_route_to_closest(const PharaohClosestRouteContext *c,int32_t walker,const int32_t *targets,int32_t count)
{
    PharaohWalkerQueryRecord *w=&c->walkers[walker];
    int32_t slot,choice=0,length=0;
    int eight=1;
    w->slot_link_id=0; w->route_progress=0; w->route_length=0;
    if(!pharaoh_walker_route_get_first_available(c->walkers,walker,c->route_owners,&slot)) return 0;
    if(w->is_boat) {
        if(*c->suppress_flood==1) c->build_water_distances(c->user_data,*c->river_x,*c->river_y);
        else if(w->is_boat==2) c->build_water_distances(c->user_data,w->x,w->y);
        else (void)pharaoh_water_routing_build_distance(c->water,w->x,w->y);
        if(w->is_boat==2) length=c->build_water(c->user_data,slot,w->x,w->y,w->destination_x,w->destination_y,1);
        else {
            if(w->type==WalkerTypeWarship && (w->action_state==WarshipActionMovingToAttack || w->transport_order_15c==9)) {
                const uint32_t payload=(uint32_t)w->fast_run_tile_limit;
                length=c->build_special_ship(c->user_data,slot,w->x,w->y,w->destination_x,w->destination_y,payload);
            }
            if(!length) length=c->build_water(c->user_data,slot,w->x,w->y,w->destination_x,w->destination_y,0);
        }
        choice=length;
    } else {
        switch(w->terrain_usage) {
        case 2:
            choice=c->find_mode2(c->user_data,w->x,w->y,targets,count,0,100000);
            if(!choice) choice=c->find_fallback2(c->user_data,w->x,w->y,targets,count);
            break;
        case 4: eight=0; choice=c->find_mode4(c->user_data,w->x,w->y,targets,count); break;
        case 0: case 5: choice=pharaoh_map_routing_citizen_find_first_of_any(c->citizen,w->x,w->y,targets,count); break;
        case 1: case 3: {
            uint8_t mode=w->terrain_usage;
            eight=0; choice=c->find_road(c->user_data,w->x,w->y,targets,count);
            if(!choice && mode==3) { eight=1; choice=c->find_fallback3(c->user_data,w->x,w->y,targets,count); }
            break;
        }
        case 9: choice=c->find_mode9(c->user_data,w->x,w->y,targets,count); break;
        case 10: choice=c->find_mode10(c->user_data,w->x,w->y,targets,count); break;
        default: return 0;
        }
        if(!choice) return 0;
        int32_t relative=(int32_t)((uint32_t)targets[choice-1]-(uint32_t)*c->grid_origin);
        w->destination_x=(int16_t)(relative%228);
        w->destination_y=(int16_t)(relative/228);
        if(!eight) length=c->build_land(c->user_data,4,slot,w->x,w->y,w->destination_x,w->destination_y);
        if(eight || length<=0) length=c->build_land(c->user_data,8,slot,w->x,w->y,w->destination_x,w->destination_y);
    }
    /* A target can be selected even when the path cannot be constructed. */
    if(length!=0) {
        pharaoh_walker_detach_slot_link(c->walkers,c->route_owners,walker);
        w->slot_link_id=(int16_t)slot;
        w->route_length=(int16_t)length;
        c->route_owners[slot]=(int16_t)walker;
    }
    return choice;
}
int32_t pharaoh_walker_route_to_closest_callback(void *c,int32_t walker,const int32_t *targets,int32_t count)
{ return pharaoh_walker_route_to_closest(c,walker,targets,count); }
