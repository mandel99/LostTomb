#include "pharaoh/walker/transport_unload_live.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/walker/walker_state_ids.h"
static void position(PharaohWalkerQueryRecord *a,int32_t x,int32_t y,int32_t origin)
{
    a->previous_x=(int16_t)x;a->x=(int16_t)x;
    a->previous_y=(int16_t)y;a->y=(int16_t)y;
    a->grid_offset=(int32_t)((uint32_t)origin+(uint32_t)x+(uint32_t)y*228u);
    a->cross_country_x=(int16_t)(a->x*15);a->cross_country_y=(int16_t)(a->y*15);
}
void pharaoh_transport_unload_live(const PharaohTransportUnloadLive *c,int32_t ship,int32_t building)
{
    int32_t group=c->walkers[ship].formation_id;
    int32_t count=pharaoh_walker_formation_positive_count(c->walkers,ship,(const int32_t (*)[11])c->passengers);
    for(int32_t i=0;i<count;i++){
        int32_t id=c->passengers[group][i];c->passengers[group][i]=-1;
        PharaohWalkerQueryRecord *a=&c->walkers[id];
        if(a->state!=WalkerStateAlive||a->action_state!=WalkerActionOnFerry)continue;
        const PharaohBuildingTypeRecord *b=&c->buildings[building];
        pharaoh_map_has_road_access(c->road,b->x,b->y,2);
        position(a,c->road->result_x,c->road->result_y,*c->grid_origin);
        a->action_state=a->action_state_before_6_7;a->progress_on_tile=15;
        pharaoh_walker_attach_to_tile(c->tile_chain,id);
        for(int32_t j=1;j<2000;j++){
            PharaohWalkerQueryRecord *p=&c->walkers[j];int32_t leader;
            switch(p->type){
                case WalkerTypeCaravanDonkey:leader=pharaoh_caravan_leader_of_donkey(c->walkers,j);break;
                case WalkerTypeDeliveryBoy:leader=pharaoh_delivery_boy_find_buyer(c->walkers,j);break;
                case WalkerTypeSled:case WalkerTypeSledPuller:leader=pharaoh_walker_train_leader(c->walkers,j);break;
                default:continue;
            }
            if(leader==id){position(p,a->x,a->y,*c->grid_origin);a->progress_on_tile=15;pharaoh_walker_attach_to_tile(c->tile_chain,j);}
        }
    }
}
