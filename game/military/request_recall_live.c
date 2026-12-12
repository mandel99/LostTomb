#include "pharaoh/military/request_recall_live.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/military/transport_boats.h"
#include "pharaoh/military/formation_ids.h"
#include "pharaoh/walker/walker_state_ids.h"
void pharaoh_formation_recall_request_live(const PharaohRequestRecallLive *c,int32_t request)
{
    PharaohNativeLegionRecord *f=c->legions->formations;PharaohWalkerQueryRecord *w=c->legions->walkers;
    for(int32_t i=1;i<50;i++){
        PharaohNativeLegionRecord *r=&f[i];
        if(r->state!=FormationStateInUse||!r->kind||r->deployment_status!=request)continue;
        r->deployment_status=-1;
        if(!pharaoh_formation_legion_is_on_ship(r->member_ids,w)){
            unsigned n=r->member_count;
            for(unsigned j=0;j<n;j++){int32_t id=r->member_ids[j];if(id>0&&w[id].state==WalkerStateAlive&&w[id].action_state!=WalkerActionDying)w[id].action_state=SoldierActionReturningFromKingdom;}
        }else{
            int32_t id=pharaoh_walker_find_legion_transport_ship(c->legions,i);
            /* The ship sails back towards the formation's position (+0x2E/+0x30). */
            if(id){PharaohWalkerQueryRecord *a=&w[id];int32_t x=0,y=0;
                a->source_x=a->x;a->source_y=a->y;
                pharaoh_legion_water_farthest_on_line(c->line,a->x,a->y,r->x,r->y,&x,&y);
                a->destination_x=(int16_t)x;a->destination_y=(int16_t)y;
                a->ship_landing_x=r->x;a->ship_landing_y=r->y;a->action_state=TransportShipActionRelanding;
            }
        }
    }
    int32_t old_x=*c->map_result_x,old_y=*c->map_result_y;
    for(int32_t i=1;i<2000;i++){
        PharaohWalkerQueryRecord *a=&w[i];
        if(!a->state||a->type!=WalkerTypeWarship||a->request_event_id!=request||a->owner!=*c->current_player)continue;
        a->source_x=a->x;a->source_y=a->y;
        const PharaohBuildingTypeRecord *b=&c->buildings[a->building_id];
        pharaoh_map_water_tile_next_to(c->ferry,b->x,b->y,b->size);
        a->destination_x=(int16_t)*c->map_result_x;a->destination_y=(int16_t)*c->map_result_y;
        a->request_event_id=-1;*c->map_result_x=old_x;*c->map_result_y=old_y;a->action_state=WarshipActionReturning;
    }
}
