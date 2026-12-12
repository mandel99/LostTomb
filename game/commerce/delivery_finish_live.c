#include "pharaoh/commerce/delivery_finish_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/building/building_type_ids.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohBuildingTypeRecord,destination_payload_total)==0x106,"payload total");
_Static_assert(offsetof(PharaohWalkerQueryRecord,entertainment_building_id)==0x5e,"delivery destination");
static int uses_resource_model(int32_t type){
    if(type>=0x6e&&type<=0x72)return 1;
    switch(type){case 0x20:case 0x2f:case 0x33:case 0x35:case 0x4a:case 0xb1:case 0xb2:case 0xbb:case 0xbc:case 0xbd:case 0xc2:case 0xcb:case 0xcc:case 0xcd:case 0xe2:case 0xe7:case 0xe8:case 0xe9:return 1;default:return 0;}
}
/* Native jump table at 0048B22C, keys 1..26. */
static const int8_t resource_map[26]={16,-1,24,20,11,25,12,10,14,18,22,23,9,28,21,17,29,30,-1,32,2,8,31,13,33,34};
void pharaoh_delivery_finish_live(PharaohDeliveryFinishLive *c,int32_t amount,uint32_t walker,uint32_t mode){
    PharaohWalkerQueryRecord *w=&c->destination->walkers[walker];PharaohBuildingTypeRecord *b=&c->buildings[w->entertainment_building_id];
    if(uses_resource_model(b->building_type)){
        int32_t resource=b->secondary_resource_model;int32_t mapped=resource>=1&&resource<=26?resource_map[resource-1]:-1;
        if(b->building_type==BuildingBrickworks&&w->resource_id==mapped)b->destination_payload_total=(int16_t)((uint16_t)b->destination_payload_total-1u);
        else b->destination_walker_count=(int16_t)((uint16_t)b->destination_walker_count-1u);
    }else if(b->building_type==BuildingGranary){b->destination_walker_count=(int16_t)((uint16_t)b->destination_walker_count-1u);b->destination_payload_total=(int16_t)((uint16_t)b->destination_payload_total-w->destination_payload_074);}
    if(amount==(int16_t)w->destination_payload_074){w->action_state=CartPusherActionReturning;w->wait_ticks=0;w->destination_x=w->source_x;w->destination_y=w->source_y;w->destination_payload_074=0;return;}
    w->destination_payload_074=(uint16_t)(w->destination_payload_074-(uint32_t)amount);
    uint32_t target=pharaoh_delivery_choose_destination_live(c->destination,walker,mode);
    if(!target){w->action_state=CartPusherActionWaiting;w->wait_ticks=0;return;}
    switch(c->buildings[target].building_type){case BuildingGranary:case BuildingGranaryUp:w->action_state=CartPusherActionToGranary;break;case BuildingStorageYard:case BuildingStorageRoom:case BuildingStorageYardUp:w->action_state=CartPusherActionToStorageYard;break;case BuildingRecruiter:w->action_state=CartPusherActionToRecruiter;break;default:w->action_state=CartPusherActionToWorkshop;break;}
    int16_t x=(int16_t)*c->result_x;w->wait_ticks=0;int16_t y=(int16_t)*c->result_y;w->destination_x=x;w->destination_y=y;
}
