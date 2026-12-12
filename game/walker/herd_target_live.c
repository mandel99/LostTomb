#include "pharaoh/walker/herd_target_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include <string.h>
#include "pharaoh/walker/walker_state_ids.h"
/* 0x004A2320 */
int32_t pharaoh_herd_find_reachable_target(const PharaohHerdTargetContext *c,int32_t x,int32_t y,int32_t maximum_length)
{
    int32_t targets[30],ids[30],count=0;
    for(int32_t i=1;i<2000;++i){
        const PharaohWalkerQueryRecord *w=&c->walkers[i];
        if(w->state!=WalkerStateAlive || !(uint8_t)WalkerTypeIsHerdAnimal(w->type))continue;
        if(w->action_state==WalkerActionDying || w->action_state==AnimalActionKilled)continue;
        const int32_t reservation=w->hunter_building_id;
        if(reservation && reservation!=c->walkers[*c->current_walker].building_id)continue;
        ids[count]=i;
        targets[count]=(int32_t)((uint32_t)*c->map_origin+(uint32_t)(int32_t)w->x+(uint32_t)((int32_t)w->y*228));
        if(++count==30)break;
    }
    if(!count)return 0;
    int32_t selected=pharaoh_map_route_find_land_fallback(c->routing,x,y,targets,count);
    if(!selected)return 0;
    int32_t current=*c->current_walker;
    if(c->walkers[current].route_length>maximum_length)return 0;
    pharaoh_walker_detach_slot_link(c->walkers,c->slot_walkers,current);
    return ids[selected-1];
}
