#include "pharaoh/building/walker_generation_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/core/percentage_scale.h"
#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/scenario/player_record.h"
#include <stddef.h>
#include "pharaoh/building/building_state_ids.h"
#include "pharaoh/walker/walker_state_ids.h"

_Static_assert(sizeof(PharaohBuildingTypeRecord)==0x108,"building stride");
_Static_assert(sizeof(PharaohWalkerQueryRecord)==0x184,"walker stride");
_Static_assert(offsetof(PharaohBuildingTypeRecord,walker_id)==0x2a,"primary slot");
_Static_assert(offsetof(PharaohBuildingTypeRecord,houses_covered)==0x18,"coverage");
_Static_assert(offsetof(PharaohBuildingTypeRecord,walker_spawn_delay)==0x32,"spawn delay");
_Static_assert(offsetof(PharaohBuildingTypeRecord,runtime_value_a6)==0xa6,"guild count");
_Static_assert(offsetof(PharaohWalkerQueryRecord,building_id)==0x5a,"home building");
_Static_assert(offsetof(PharaohWalkerQueryRecord,monument_action_120)==0x120,"monument action");
_Static_assert(offsetof(PharaohBuildingTypeRecord,loads_stored_render)==0x3c,"native stock word");
_Static_assert(offsetof(PharaohBuildingTypeRecord,secondary_input_stock)==0xcc,"secondary stock word");
_Static_assert(offsetof(PharaohBuildingTypeRecord,native_c3)==0xc3,"warning byte");
_Static_assert(offsetof(PharaohBuildingTypeRecord,bazaar_pottery_supply)==0x9e,"special slot 1");
_Static_assert(offsetof(PharaohBuildingTypeRecord,dock_walker_ids)==0xae,"dock slots");
_Static_assert(offsetof(PharaohWalkerQueryRecord,destination_payload_074)==0x74,"native payload");
_Static_assert(offsetof(PharaohBuildingTypeRecord,runtime_value_b4)==0xb4,"shipwright request / secondary market service");
_Static_assert(offsetof(PharaohBuildingTypeRecord,shipwright_boat_id)==0xb6,"storage / market secondary slot");
_Static_assert(offsetof(PharaohBuildingTypeRecord,farm_progress)==0x54,"shipwright build progress");
_Static_assert(offsetof(PharaohBuildingTypeRecord,linked_ferry_building_id)==0xc4,"ferry link");
_Static_assert(offsetof(PharaohBuildingTypeRecord,storage_id)==0xc1,"storage selector");
_Static_assert(offsetof(PharaohBuildingTypeRecord,industry_orientation)==0xaa,"temple road parameter");
_Static_assert(offsetof(PharaohWalkerQueryRecord,formation_id)==0x11c,"ferry path ID");
_Static_assert(offsetof(PharaohWalkerQueryRecord,transport_state_124)==0x124,"ship construction state");
_Static_assert(offsetof(PharaohWalkerQueryRecord,hit_points)==0x128 && offsetof(PharaohWalkerQueryRecord,maximum_hit_points)==0x12c,"ship hit points");
_Static_assert(offsetof(PharaohWalkerQueryRecord,name_id)==0x70 && offsetof(PharaohWalkerQueryRecord,name_group)==0x98,"priest name");
_Static_assert(offsetof(PharaohWalkerQueryRecord,carried_goods)==0x9c && offsetof(PharaohWalkerQueryRecord,buyer_amounts)==0xbc,"buyer arrays");
_Static_assert(offsetof(PharaohWalkerQueryRecord,carrier_stock_index)==0x7a,"requested resource");
static PharaohScenarioPlayerRuntime *player(const PharaohWalkerGenerationLive *c){
    return (PharaohScenarioPlayerRuntime *)(void *)c->players+*c->current_player;
}
static void warning(PharaohBuildingTypeRecord *b){if(b->houses_covered<=0)b->native_c3=2;}
static bool road(PharaohWalkerGenerationLive *c,int32_t id,int limit){
    PharaohBuildingTypeRecord *b=&c->buildings[id];
    if(!pharaoh_map_has_road_access(c->road,b->x,b->y,b->size))return false;
    if(b->houses_covered<=limit)pharaoh_work_camp_spawn_floodplain_walker(c->camp,id);
    return true;
}
static bool valid_slot(PharaohWalkerGenerationLive *c,int32_t id,uint8_t type){
    PharaohBuildingTypeRecord *b=&c->buildings[id];
    if(b->walker_id<=0)return false;
    const PharaohWalkerQueryRecord *w=&c->walkers[b->walker_id];
    if(w->state&&(w->type==type||!w->type)&&w->building_id==id)return true;
    b->walker_id=0;return false;
}
static int32_t percent(PharaohWalkerGenerationLive *c,const PharaohBuildingTypeRecord *b){
    return pharaoh_scale_value_to_percent(b->num_workers,c->models[b->building_type].laborers).value;
}
/* Native thresholds use strict > after incrementing an unsigned byte. */
static int32_t interval(int32_t p,const uint8_t ticks[5]){
    if(p<1)return -1;
    return ticks[p>=100?0:p>=75?1:p>=50?2:p>=25?3:4];
}
static bool delayed(PharaohWalkerGenerationLive *c,PharaohBuildingTypeRecord *b,const uint8_t ticks[5]){
    int32_t t=interval(percent(c,b),ticks);
    if(t<0)return false;
    uint8_t *delay=&b->walker_spawn_delay;++*delay;return *delay>t;
}
static int32_t spawn(PharaohWalkerGenerationLive *c,PharaohBuildingTypeRecord *b,int type,int dir,bool at_building){
    int32_t x=at_building?b->x:c->road->result_x,y=at_building?b->y:c->road->result_y;
    return pharaoh_walker_create(c->create,b->player,type,x,y,(int8_t)dir);
}
static void home(PharaohWalkerGenerationLive *c,int32_t w,int32_t id,uint8_t action,bool patrol){
    c->walkers[w].action_state=action;c->walkers[w].building_id=(int16_t)id;
    if(patrol)pharaoh_walker_patrol_set_target(c->patrol,w);
}
static void spawn_slot(PharaohWalkerGenerationLive *c,int32_t id,int type,int16_t *slot,uint8_t action,bool patrol){
    PharaohBuildingTypeRecord *b=&c->buildings[id];b->walker_spawn_delay=0;
    int32_t w=spawn(c,b,type,0,false);*slot=(int16_t)w;home(c,w,id,action,patrol);
}
static const uint8_t slow[5]={7,15,30,50,80}, fast[5]={3,7,15,29,44}, immediate[5]={0,1,3,7,15};
static const uint8_t middle[5]={5,10,20,35,60}, very_slow[5]={7,15,30,60,90}, triple[5]={6,12,20,40,70};
/* Service and resource cases, with their original entry addresses. */
static void stocked(PharaohWalkerGenerationLive *c,int32_t id,int type,int model,bool second){
    PharaohBuildingTypeRecord *b=&c->buildings[id];warning(b);
    if(valid_slot(c,id,(uint8_t)type)||!road(c,id,50)||!delayed(c,b,slow))return;
    int32_t cost=c->models[model].walker_cost;
    if(b->loads_stored_render<cost||(second&&b->secondary_input_stock<cost))return;
    b->loads_stored_render=(int16_t)((uint16_t)b->loads_stored_render-(uint16_t)cost);
    if(second)b->secondary_input_stock=(int16_t)((uint16_t)b->secondary_input_stock-(uint16_t)cost);
    spawn_slot(c,id,type,&b->walker_id,12,true);
}
static void generic_service(PharaohWalkerGenerationLive *c,int32_t id,int type,int limit,const uint8_t ticks[5],bool check_slot,uint8_t action,bool patrol){
    PharaohBuildingTypeRecord *b=&c->buildings[id];warning(b);
    if(check_slot&&valid_slot(c,id,(uint8_t)type))return;
    if(road(c,id,limit)&&delayed(c,b,ticks))spawn_slot(c,id,type,&b->walker_id,action,patrol);
}
static void entertainment(PharaohWalkerGenerationLive *c,int32_t id,int n){
    PharaohBuildingTypeRecord *b=&c->buildings[id];warning(b);
    if(pharaoh_building_follow_link(c->buildings,id)!=id)return;
    if(n==1&&valid_slot(c,id,WalkerTypeJuggler))return;
    if(!road(c,id,50))return;
    if(n==1){if(delayed(c,b,fast)&&b->runtime_value_a7)spawn_slot(c,id,WalkerTypeJuggler,&b->walker_id,12,true);return;}
    if(b->bazaar_pottery_supply&&b->bazaar_jewelry_supply&&(n==2||b->bazaar_linen_supply))return;
    if(!delayed(c,b,n==2?fast:triple))return;
    if(b->runtime_value_a7&&!b->bazaar_pottery_supply){spawn_slot(c,id,WalkerTypeJuggler,&b->bazaar_pottery_supply,12,true);if(n==2)return;}
    if(b->runtime_value_a8&&!b->bazaar_jewelry_supply)spawn_slot(c,id,WalkerTypeMusician,&b->bazaar_jewelry_supply,12,true);
    if(n==3&&b->bazaar_linen_buyer_enabled&&!b->bazaar_linen_supply)spawn_slot(c,id,WalkerTypeDancer,&b->bazaar_linen_supply,12,true);
}
static void tower(PharaohWalkerGenerationLive *c,int32_t id){
    PharaohBuildingTypeRecord *b=&c->buildings[id];warning(b);
    if(!road(c,id,50)||b->num_workers<=0)return;
    if(!b->walker_id4&&b->walker_id){int32_t w=spawn(c,b,WalkerTypeBallista,0,true);b->walker_id4=(int16_t)w;c->walkers[w].building_id=(int16_t)id;c->walkers[w].action_state=8;}
    (void)valid_slot(c,id,WalkerTypeSentry);if(b->walker_id<=0)*c->soldiers_available=2;
}
static void industry(PharaohWalkerGenerationLive *c,int32_t id,bool *farm_seen){
    PharaohBuildingTypeRecord *b=&c->buildings[id];warning(b);
    if(!road(c,id,50)||valid_slot(c,id,WalkerTypeDeliveryMan))return;
    int32_t payload=100;
    if((uint8_t)pharaoh_building_is_farm(c->buildings,id)){
        payload=pharaoh_farm_harvest_loads(c->farm,id);if(!payload)return;*farm_seen=true;
    }else if(!c->produced(c->user,id))return;
    c->start_production(c->user,id);
    int32_t w=spawn(c,b,WalkerTypeDeliveryMan,4,false);uint8_t resource=b->resource_id;
    b->walker_id=(int16_t)w;c->walkers[w].action_state=CartPusherActionWaiting;c->walkers[w].destination_payload_074=(uint16_t)payload;
    c->walkers[w].resource_id=resource;c->walkers[w].building_id=(int16_t)id;c->walkers[w].wait_ticks=30;
    /* Native local byte is sticky across buildings in this tick. */
    if(*farm_seen&&b->building_type==BuildingGrainFarm&&player(c)->resource_permissions[9]==0){
        w=spawn(c,b,WalkerTypeDeliveryMan,4,false);b->shipwright_boat_id=(int16_t)w;
        c->walkers[w].action_state=CartPusherActionWaiting;c->walkers[w].destination_payload_074=100;c->walkers[w].resource_id=9;c->walkers[w].building_id=(int16_t)id;c->walkers[w].wait_ticks=30;
    }
}
static void dock_slots(PharaohWalkerGenerationLive *c,int32_t id){
    PharaohBuildingTypeRecord *b=&c->buildings[id];warning(b);if(!road(c,id,50))return;
    int32_t p=percent(c,b),want=p<=0?0:p<50?1:p<75?2:3,count=0;
    for(int i=0;i<3;i++){int16_t w=b->dock_walker_ids[i];if(!w)continue;
        if(c->walkers[w].type==WalkerTypeDocker&&c->walkers[w].building_id==id)++count;else b->dock_walker_ids[i]=0;}
    if(count>want){for(int i=2;i>=0;i--)if(b->dock_walker_ids[i]){c->walkers[b->dock_walker_ids[i]].state=2;break;}return;}
    if(count==want)return;
    int32_t w=spawn(c,b,WalkerTypeDocker,4,false);home(c,w,id,8,false);
    for(int i=0;i<3;i++)if(!b->dock_walker_ids[i]){b->dock_walker_ids[i]=(int16_t)w;break;}
}
static bool temple_bonus(PharaohWalkerGenerationLive *c,int32_t group,uint32_t upgrade){
    if(!player(c)->temple_complex_enabled)return false;
    if(pharaoh_building_group_index(c->buildings,player(c)->temple_complex_building_id)!=group)return false;
    return pharaoh_temple_upgrade_present(c->buildings,player(c)->temple_complex_building_id,upgrade);
}
static void stocked_patrol(PharaohWalkerGenerationLive *c,int32_t id,int t){
    static const uint8_t expensive[5]={5,10,25,50,100};
    PharaohBuildingTypeRecord *b=&c->buildings[id];int type=t==BuildingScribalSchool?0x1d:t==BuildingLibrary?0x1e:0x22;
    warning(b);if(valid_slot(c,id,(uint8_t)type)||!road(c,id,50)||!delayed(c,b,t==BuildingMortuary?fast:expensive))return;
    int32_t cost=c->models[t].walker_cost;
    if(temple_bonus(c,t==BuildingMortuary?3:2,t==BuildingMortuary?1:2))cost=pharaoh_adjust_by_percentage(cost,c->models[t==BuildingMortuary?68:67].walker_cost);
    if(b->loads_stored_render<cost)return;
    b->loads_stored_render=(int16_t)((uint16_t)b->loads_stored_render-(uint16_t)cost);b->walker_spawn_delay=0;
    if(t==BuildingScribalSchool&&!*c->tutorial_override&&*c->mission_id==*c->tutorial_mission&&!*c->tutorial_blocked&&*c->tutorial_ready){*c->tutorial_counter=0;pharaoh_tutorial_set_flag(c->tutorial,12);}
    int32_t w=spawn(c,b,type,0,false);b->walker_id=(int16_t)w;home(c,w,id,1,true);
}
static void water_supply(PharaohWalkerGenerationLive *c,int32_t id){
    static const uint8_t ticks[5]={1,3,7,15,29};
    PharaohBuildingTypeRecord *b=&c->buildings[id];pharaoh_water_supply_update_image(c->water_supply,id);warning(b);
    if(valid_slot(c,id,WalkerTypeWaterCarrier)||!pharaoh_map_has_road_access(c->road,b->x,b->y,b->size)||!b->farm_water_access)return;
    if(b->houses_covered<=50)pharaoh_work_camp_spawn_floodplain_walker(c->camp,id);
    int32_t p=percent(c,b);if(c->desirability[b->grid_offset]<30)p/=2;
    int32_t t=interval(p,ticks);if(t>=0&&++b->walker_spawn_delay>t)spawn_slot(c,id,WalkerTypeWaterCarrier,&b->walker_id,1,true);
}
static void clear_secondary(PharaohWalkerGenerationLive *c,PharaohBuildingTypeRecord *b,int type){
    int w=b->runtime_value_b4;if(w&&(c->walkers[w].state!=WalkerStateAlive||c->walkers[w].type!=type))b->runtime_value_b4=0;
}
static void gold_carrier(PharaohWalkerGenerationLive *c,int32_t id){
    PharaohBuildingTypeRecord *b=&c->buildings[id];warning(b);clear_secondary(c,b,0x19);
    if(!road(c,id,50)||valid_slot(c,id,WalkerTypeDeliveryMan)||!b->walker_spawn_delay)return;
    b->walker_spawn_delay=0;b->pyramid_worker_id_64=0;
    player(c)->exports_accumulator+=100u;b->resource_id=7;
    int w=spawn(c,b,WalkerTypeDeliveryMan,4,false);c->walkers[w].action_state=CartPusherActionWaiting;c->walkers[w].destination_payload_074=100;
    if(temple_bonus(c,0,2))c->walkers[w].destination_payload_074=200;
    c->walkers[w].resource_id=7;b->walker_id=(int16_t)w;c->walkers[w].building_id=(int16_t)id;c->walkers[w].wait_ticks=30;
}
/* The native hut and meeting place (water_image_* hold their image base and
   the random grid) spawn the indigenous native and the native trader. */
static void water_service(PharaohWalkerGenerationLive *c,int32_t id,int type){
    PharaohBuildingTypeRecord *b=&c->buildings[id];
    if(type==BuildingNativeHut){
        c->image_grid[b->grid_offset]=(uint32_t)*c->water_image_base+(c->water_image_flags[b->grid_offset]&1u);
        if(valid_slot(c,id,WalkerTypeIndigenousNative)||b->subtype<=0)return;
    }else{
        pharaoh_map_place_surface_square(c->surface,(uint16_t)id,b->x,b->y,2,2,(uint32_t)*c->water_image_base+2u,8);
        if(player(c)->walker_generation_spawn_gate<=0||valid_slot(c,id,WalkerTypeNativeTrader))return;
    }
    if(!pharaoh_map_find_permitted_neighbor(c->water,b->x,b->y,b->size))return;
    if(++b->walker_spawn_delay>(type==BuildingNativeHut?4:8))spawn_slot(c,id,type==BuildingNativeHut?WalkerTypeIndigenousNative:WalkerTypeNativeTrader,&b->walker_id,10,false);
}
static void recruiter(PharaohWalkerGenerationLive *c,int32_t id){
    static const uint8_t ticks[5]={8,12,16,32,48};
    PharaohBuildingTypeRecord *b=&c->buildings[id];warning(b);
    if(!road(c,id,100)||!delayed(c,b,ticks))return;
    b->walker_spawn_delay=0;(void)pharaoh_map_has_road_access(c->road,b->x,b->y,b->size);
    if(!pharaoh_recruiter_create_tower_sentry(c->recruiter,id))c->recruit_soldier(c->user,id);
}
/* 462B68 / 462E88: advance the two 31-bit LFSRs, matching native
 * store order. Seed_3 is untouched; the previous seven-bit value enters the pool. */
static int16_t gatherer_wait(PharaohRandomGeneratorContext *c){
    PharaohRandomGeneratorValues *v=c->values;
    int32_t i=*c->pool_index;c->pool[i]=v->random_1_7_bit;
    *c->pool_index=i+1;if(*c->pool_index>=100)*c->pool_index=0;
    uint32_t a=v->seed_1,b=v->seed_2;
    for(int j=0;j<31;j++){a=(a>>1)|(((a^(a>>4))&1u)<<30);b=(b>>1)|(((b^(b>>4))&1u)<<30);}
    v->seed_1=a;v->random_1_3_bit=a&7;v->seed_2=b;v->random_2_15_bit=b&0x7fff;
    v->random_1_15_bit=a&0x7fff;v->random_2_7_bit=b&0x7f;v->random_2_3_bit=b&7;
    v->random_1_7_bit=a&0x7f;return (int16_t)((a&0x7fff)%30u);
}
static void gatherers(PharaohWalkerGenerationLive *c,int32_t id,int t){
    PharaohBuildingTypeRecord *b=&c->buildings[id];warning(b);
    if(!road(c,id,50))return;
    const int16_t *permissions=player(c)->resource_permissions;
    if(pharaoh_building_resource_is_permitted(c->buildings,id,permissions))return;
    int32_t p=percent(c,b);if(p<1)return;
    bool first=t==BuildingWoodCutter;
    int32_t want=first?(p>=100?3:p>=50?2:1):(p>=100?5:p>=75?4:p>=50?2:1);
    if(!valid_slot(c,id,WalkerTypeDeliveryMan)&&(first?b->loads_stored_render>=100:b->loads_stored_render>50)){
        int32_t w=spawn(c,b,WalkerTypeDeliveryMan,4,false);b->walker_id=(int16_t)w;
        b->loads_stored_render=(int16_t)((uint16_t)b->loads_stored_render-100u);
        if(first)b->resource_id=0x14;
        c->walkers[w].action_state=CartPusherActionWaiting;c->walkers[w].resource_id=first?0x14:0x16;
        c->walkers[w].building_id=(int16_t)id;c->walkers[w].wait_ticks=30;c->walkers[w].destination_payload_074=100;
    }
    int32_t space=500-b->loads_stored_render,cost=first?25:50;
    if(want*cost>space)want=space/cost;
    uint8_t type=first?0x4b:0x5a;
    if(b->runtime_value_a6>5)b->runtime_value_a6=(uint8_t)pharaoh_walker_count_assigned_to_building(c->walkers,id,type);
    if(first){if(b->runtime_value_a6>=want||!*c->gatherer_enabled_4b)return;b->walker_spawn_delay=0;}
    else{uint8_t enabled=*c->gatherer_enabled_5a;b->walker_spawn_delay=0;if(!enabled)return;}
    while(b->runtime_value_a6<want){
        int32_t w=spawn(c,b,type,0,false);c->walkers[w].action_state=LumberjackActionLookingForTree;c->walkers[w].building_id=(int16_t)id;
        int16_t wait=gatherer_wait(c->random);++b->runtime_value_a6;c->walkers[w].wait_ticks=wait;
    }
}
/* 4666CE: shipwright request flags and construction progress. */
static void shipwright(PharaohWalkerGenerationLive *c,int32_t id){
    PharaohBuildingTypeRecord *b=&c->buildings[id];warning(b);
    if(!road(c,id,50))return;
    uint16_t order=(uint16_t)b->runtime_value_b4;
    unsigned mode=order&0xf000u;
    if(!mode){
        int32_t type;
        if(c->boat_order_pop(c->user,id,&type))b->runtime_value_b4=(int16_t)(type|0x2000);
        else if(c->boat_needed(c->user,&type)&&((type!=WalkerTypeTransport&&type!=WalkerTypeWarship)||b->loads_stored_render>=100))b->runtime_value_b4=(int16_t)(type|0x1000);
        return;
    }
    if(mode!=0x1000&&mode!=0x2000){b->runtime_value_b4=0;return;}
    int32_t p=percent(c,b),rate=p>=100?10:p>=75?8:p>=50?6:p>=25?4:p>0?2:0;
    int32_t type=order&0xfff;
    if(mode==0x1000){
        int32_t dest=c->boat_destination(c->user,(uint32_t)type);
        if(!dest){b->runtime_value_b4=0;b->farm_progress=0;return;}
        if(b->loads_stored_render<100&&!*c->free_boats&&type!=WalkerTypeFishingBoat){
            int32_t wanted;rate=0;
            if(c->boat_needed(c->user,&wanted)&&wanted==0x19){b->runtime_value_b4=0;b->farm_progress=0;}
        }
        b->farm_progress=(int16_t)((uint16_t)b->farm_progress+(uint16_t)rate);
        if(b->farm_progress<160)return;
        b->farm_progress=0;
        if(!c->water_next(c->user,b->x,b->y,b->size))return;
        int32_t w=spawn(c,b,type,0,false);
        PharaohWalkerQueryRecord *v=&c->walkers[w];v->action_state=8;
        if(type==WalkerTypeFishingBoat){v->transport_state_124=0;v->hit_points=*c->fishing_boat_work;v->maximum_hit_points=*c->fishing_boat_work;}
        else {b->loads_stored_render=(int16_t)((uint16_t)b->loads_stored_render-100u);if(type==WalkerTypeTransport)c->boat_init_transport(c->user,w);else c->boat_init_combat(c->user,w);}
        v->building_id=(int16_t)dest;c->buildings[dest].shipwright_boat_id=(int16_t)w;b->runtime_value_b4=0;
    }else{
        PharaohWalkerQueryRecord *v=&c->walkers[type];
        if(v->state==WalkerStateDead){b->runtime_value_b4=0;return;}
        if(b->loads_stored_render<1&&!*c->free_boats)return;
        int32_t hp=(int32_t)((uint32_t)v->hit_points+(uint32_t)rate);v->hit_points=hp;
        if(!*c->free_boats)b->loads_stored_render=(int16_t)((uint16_t)b->loads_stored_render-1u);
        if(hp>=v->maximum_hit_points){v->hit_points=v->maximum_hit_points;b->runtime_value_b4=0;v->action_state=8;}
    }
}
/* 466A65: ferry boat. Native evaluates both staffing percentages, but uses
 * only the first result for the interval. */
static void ferry_boat(PharaohWalkerGenerationLive *c,int32_t id){
    PharaohBuildingTypeRecord *b=&c->buildings[id];
    if(!road(c,id,50))return;
    int32_t p=percent(c,b),other=b->linked_ferry_building_id;
    (void)percent(c,&c->buildings[other]);
    if(other<0||p<1)return;
    int32_t delay=p>=100?3:p>=75?7:p>=50?15:p>=25?29:-1;
    if(++b->walker_spawn_delay<=delay)return;
    b->walker_spawn_delay=0;
    if(valid_slot(c,id,WalkerTypeFerryBoat)||!c->water_next(c->user,b->x,b->y,b->size))return;
    int32_t w=spawn(c,b,WalkerTypeFerryBoat,0,false),path=c->ferry_allocate(c->user);
    b->walker_id=(int16_t)w;c->walkers[w].formation_id=path;c->walkers[w].action_state=FerryActionIdle;
    for(int i=0;i<10;i++)c->ferry_path_words[path*11+i]=-1;
    c->walkers[w].building_id=(int16_t)id;
}
/* 4650C9: stock carrier and walker 0x49 generation. */
static void stock_gatherers(PharaohWalkerGenerationLive *c,int32_t id){
    PharaohBuildingTypeRecord *b=&c->buildings[id];warning(b);
    if(!road(c,id,100))return;
    int32_t p=percent(c,b);if(p<1)return;
    int32_t want=p>=100?3:p>=75?2:p>=25?1:0;
    if(!valid_slot(c,id,WalkerTypeDeliveryMan)&&b->loads_stored_render>0){
        int32_t w=spawn(c,b,WalkerTypeDeliveryMan,4,false);
        player(c)->imports_accumulator+=100u;
        b->walker_id=(int16_t)w;PharaohWalkerQueryRecord *v=&c->walkers[w];
        v->action_state=CartPusherActionWaiting;v->resource_id=8;v->building_id=(int16_t)id;v->wait_ticks=30;v->destination_payload_074=100;
        if(temple_bonus(c,0,2))v->destination_payload_074=(uint16_t)(v->destination_payload_074*2u);
        b->loads_stored_render=(int16_t)((uint16_t)b->loads_stored_render-100u);b->resource_id=8;
    }
    int32_t space=500-b->loads_stored_render;if(want*100>space)want=space/100;
    if(b->runtime_value_a6>5)b->runtime_value_a6=(uint8_t)pharaoh_walker_count_assigned_to_building(c->walkers,id,0x49);
    if(b->runtime_value_a6>=want)return;
    b->walker_spawn_delay=0;
    while(b->runtime_value_a6<want){
        int32_t w=spawn(c,b,WalkerTypeHunter,0,false);PharaohWalkerQueryRecord *v=&c->walkers[w];
        v->action_state=HunterActionResting;v->building_id=(int16_t)id;
        (void)gatherer_wait(c->random);v->wait_ticks=(int16_t)(c->random->values->random_1_15_bit&31u);++b->runtime_value_a6;
    }
}
/* 4656EE: temples and temple complexes, priest names cycle per deity. */
static void priest(PharaohWalkerGenerationLive *c,int32_t id){
    static const uint8_t ticks[5]={3,7,10,15,20};
    PharaohBuildingTypeRecord *b=&c->buildings[id];
    if(b->runtime_value_038)return;
    warning(b);if(valid_slot(c,id,WalkerTypePriest))return;
    if(b->building_type>=BuildingTempleComplexOsiris&&b->building_type<=BuildingTempleComplexBast){
        if(!c->temple_road(c->user,b->x,b->y,b->industry_orientation))return;
    }else if(!pharaoh_map_has_road_access(c->road,b->x,b->y,b->size))return;
    if(b->houses_covered<=50)pharaoh_work_camp_spawn_floodplain_walker(c->camp,id);
    int32_t p=percent(c,b),delay=c->models[b->building_type].laborers<=0?7:interval(p,ticks);
    if(delay<0||++b->walker_spawn_delay<=delay)return;
    b->walker_spawn_delay=0;
    int32_t w=spawn(c,b,WalkerTypePriest,0,false);b->walker_id=(int16_t)w;home(c,w,id,1,false);
    int32_t group=pharaoh_building_group_index(c->buildings,(int16_t)id);
    if(group>=0&&group<5){
        int32_t *n=&c->priest_name_counters[4-group];
        c->walkers[w].name_id=(int16_t)*n;*n=(int32_t)((uint32_t)*n+1u);
        c->walkers[w].name_group=0x10a+group;if(*n>=16)*n=0;
    }
    pharaoh_walker_patrol_set_target(c->patrol,w);
}
/* 464A17: market service and two buyer slots. 4671C0 maps food IDs
 * to WORD offsets within the market's native stock record. */
static const int8_t market_food_slot[19]={0,1,2,3,4,5,6,7,-1,-1,-1,-1,9,-1,8,-1,10,-1,11};
static int32_t stock_word(const PharaohBuildingTypeRecord *b,int slot){
    return slot<0?b->stock_slot_none:b->stock_slots[slot];
}
static bool buyer_active(PharaohWalkerGenerationLive *c,int32_t id,int type){
    const PharaohWalkerQueryRecord *w=&c->walkers[id];return w->state==WalkerStateAlive&&(w->type==type||w->type==WalkerTypeCitizen);
}
static void market_buyer(PharaohWalkerGenerationLive *c,int32_t id,int16_t *slot,int goods,int32_t serial,int32_t items[4]){
    PharaohBuildingTypeRecord *b=&c->buildings[id];
    if(*slot){if(!buyer_active(c,*slot,WalkerTypeBazaarBuyer))*slot=0;return;}
    if(*c->market_tick%8!=serial%8)return;
    (void)pharaoh_map_has_road_access(c->road,b->x,b->y,b->size);
    uint8_t routes_ready=0;int32_t dest=c->market_destination(c->user,id,(uint8_t)goods,items,&routes_ready);
    if(dest<=0)return;
    int32_t w=spawn(c,b,WalkerTypeBazaarBuyer,0,false);*slot=(int16_t)w;PharaohWalkerQueryRecord *v=&c->walkers[w];
    v->action_state=MarketBuyerActionToSource;v->building_id=(int16_t)id;v->entertainment_building_id=(int16_t)dest;
    for(int i=0;i<4;i++){v->carried_goods[i]=items[i]; /* native +9c */
        /* Native clears the two following arrays, +ac and +bc. */
        for(int j=0;j<4;j++)((uint8_t *)v)[0xac+4*i+j]=0;
        v->buyer_amounts[i]=0;}
    PharaohBuildingTypeRecord *target=&c->buildings[dest];
    if(!pharaoh_map_has_road_access(c->road,target->x,target->y,target->size)&&!pharaoh_map_has_road_access(c->road,target->x,target->y,3)){
        v->action_state=MarketBuyerActionReturnHome;v->destination_x=v->x;v->destination_y=v->y;
    }else{v->destination_x=(int16_t)c->road->result_x;v->destination_y=(int16_t)c->road->result_y;}
}
static void market(PharaohWalkerGenerationLive *c,int32_t id,int32_t serial){
    static const uint8_t ticks[5]={2,3,4,5,10};
    PharaohBuildingTypeRecord *b=&c->buildings[id];int32_t items[4]={-1,-1,-1,-1};
    uint8_t second=c->market_image(c->user,id);warning(b);
    if(!road(c,id,50))return;
    int32_t delay=interval(percent(c,b),ticks);if(delay<0)return;
    int32_t stock=0;
    for(int i=0;i<*c->market_food_count;i++){
        int32_t r=c->market_foods[i];if(r)stock+=stock_word(b,r>=1&&r<=19?market_food_slot[r-1]:-1);
    }
    for(int i=0;i<4;i++)stock+=stock_word(b,8+i); /* the four goods slots */
    if(!valid_slot(c,id,WalkerTypeBazaarTrader)&&stock){
        if(++b->walker_spawn_delay<=delay)return;
        spawn_slot(c,id,WalkerTypeBazaarTrader,&b->walker_id,1,true);
    }else c->market_supply(c->user,id,10);
    market_buyer(c,id,&b->walker_id2,0,serial,items);
    market_buyer(c,id,&b->shipwright_boat_id,1,serial,items);
    if(second){
        if(!b->runtime_value_b4&&stock){int32_t w=spawn(c,b,WalkerTypeBazaarTrader,0,false);b->runtime_value_b4=(int16_t)w;home(c,w,id,1,true);}
        else if(!buyer_active(c,b->runtime_value_b4,WalkerTypeBazaarTrader))b->runtime_value_b4=0;
    }
}
/* 462FCF / 4633A0: storage-yard and granary cart dispatch. */
static bool slot_valid(PharaohWalkerGenerationLive *c,int32_t id,int16_t *slot,int type){
    if(*slot<=0)return false;
    PharaohWalkerQueryRecord *w=&c->walkers[*slot];
    if(w->state&&(w->type==type||!w->type)&&w->building_id==id)return true;
    *slot=0;return false;
}
static int32_t storage_cart(PharaohWalkerGenerationLive *c,PharaohBuildingTypeRecord *b){
    return pharaoh_walker_create(c->create,b->player,WalkerTypeWarehouseman,b->road_access_x,b->road_access_y,4);
}
static void storage_dispatch(PharaohWalkerGenerationLive *c,int32_t id,bool granary){
    PharaohBuildingTypeRecord *b=&c->buildings[id];
    bool first=slot_valid(c,id,&b->walker_id,WalkerTypeWarehouseman),second=slot_valid(c,id,&b->shipwright_boat_id,WalkerTypeWarehouseman);
    warning(b);
    if(granary){if(!c->granary_road(c->user,b->x,b->y))return;}
    else{
        int32_t link=id;
        for(int i=0;i<8;i++){link=c->buildings[link].next_part_building_id;if(link)c->buildings[link].native_c3=b->native_c3;}
        if(!pharaoh_map_has_road_access(c->road,b->x,b->y,b->size)&&!pharaoh_map_has_road_access(c->road,b->x,b->y,3))return;
    }
    if(b->houses_covered<=100)pharaoh_work_camp_spawn_floodplain_walker(c->camp,id);
    if(first&&second)return;
    int32_t a=0,bb=0,p1=100,p2=100,src1=0,src2=0;
    int32_t x=c->road->result_x,y=c->road->result_y;
    c->storage_requests(c->user,id,&a,&bb,&p1,&p2,&src1,&src2);
    int32_t r=c->storage_send(c->user,id,a,granary);
    c->road->result_x=x;c->road->result_y=y;
    if(r<0)return;
    if(r){
        if(first)return;
        int32_t w=storage_cart(c,b);PharaohWalkerQueryRecord *v=&c->walkers[w];
        int32_t limit=100;
        if(c->storage_resource_states[(size_t)b->storage_id*0xc4u+(unsigned)r]==3){
            static const uint8_t special[12]={0,0,0,1,1,1,0,1,1,1,1,0};
            if((r<24||r>35||special[r-24])&&r!=12&&r!=28&&r!=10)limit=400;
        }
        v->action_state=WarehousemanActionIdle;v->resource_id=(uint8_t)r;
        int32_t amount;
        if(granary){amount=stock_word(b,r);if(amount>limit)amount=limit;}
        else{amount=c->yard_amount(c->user,id,r);if(limit<amount)amount=limit;else amount=c->yard_amount(c->user,id,r);}
        v->destination_payload_074=(uint16_t)amount;v->building_id=(int16_t)id;b->walker_id=(int16_t)w;
        c->storage_remove(c->user,*c->current_player,granary?id:(int16_t)id,v->resource_id,(int16_t)v->destination_payload_074,granary);
        return;
    }
    int32_t count=c->storage_count(c->user,a,bb);if(!count)return;
    uint8_t choose_second=0,prefer_first=0;uint32_t action=0;
    c->storage_choose(c->user,p1,p2,count,&choose_second,&prefer_first,&action);
    if(!action)return;
    int16_t *slot;int32_t resource;
    if(!first){if(!src1)return;slot=&b->walker_id;resource=a;}
    else{
        if(!choose_second||second)return;
        if(prefer_first){if(!src1)return;resource=a;}else{if(!src2)return;resource=bb;}
        slot=&b->shipwright_boat_id;
    }
    int32_t w=storage_cart(c,b);PharaohWalkerQueryRecord *v=&c->walkers[w];
    v->action_state=WarehousemanActionIdle;v->resource_id=0;v->carrier_stock_index=(uint8_t)resource;v->destination_payload_074=0;*slot=(int16_t)w;v->building_id=(int16_t)id;
}
static bool guild_type(int type){return type==BuildingCarpentersGuild||type==BuildingBricklayersGuild||type==BuildingStonemasonsGuild||type==BuildingArtisansGuild;}
/* 00462180..0046235F: two scans, before the active-building pass. */
static void prelude(PharaohWalkerGenerationLive *c){
    *c->special_spawned=0;*c->reset_player_flag=0;if(*c->soldiers_available>0)--*c->soldiers_available;
    (void)c->time_get_time(c->user);int32_t top=*c->highest_building;
    for(int32_t i=1;i<=top;i++)if(guild_type(c->buildings[i].building_type))c->buildings[i].runtime_value_a6=0;
    for(int32_t i=1;i<PHARAOH_WALKER_RECORD_COUNT;i++){
        PharaohWalkerQueryRecord *w=&c->walkers[i];if(!w->state)continue;
        int type=w->type==WalkerTypeCarpenter?0xb1:w->type==WalkerTypeBricklayer?0xb2:w->type==WalkerTypeStoneMason?0xb3:w->type==WalkerTypeTombArtisan?0xe7:0;
        int id=w->building_id;if(!type||id<=0||id>top)continue;
        PharaohBuildingTypeRecord *b=&c->buildings[id];++b->runtime_value_a6;
        if(b->building_type==type&&b->runtime_value_a6>4){w->action_state=WalkerActionDying;w->monument_action_120=0;w->is_ghost=1;}
    }
    (void)c->time_get_time(c->user);(void)c->time_get_time(c->user);
}
static void pass(PharaohWalkerGenerationLive *c,int32_t id,bool *farm_seen,int32_t *market_serial){
    PharaohBuildingTypeRecord *b=&c->buildings[id];int t=b->building_type;
    if(t!=BuildingStorageRoom)b->native_c3=0;
    switch(t){
    case BuildingHouseCommonManor:case BuildingHouseSpaciousManor:case BuildingHouseElegantManor:case BuildingHouseStatelyManor:case BuildingHouseModestEstate:case BuildingHousePalatialEstate:
        if(pharaoh_map_has_road_access(c->road,b->x,b->y,b->size)&&++b->walker_spawn_delay>40&&!*c->special_spawned){b->walker_spawn_delay=0;*c->special_spawned=1;home(c,spawn(c,b,WalkerTypeScribe,4,false),id,1,true);}break;
    case BuildingSenetHouse:stocked(c,id,WalkerTypeSenetPlayer,0x20,false);break;
    case BuildingZoo:stocked(c,id,WalkerTypeZookeeper,0xe2,true);break;
    case BuildingBandstand:entertainment(c,id,2);break;case BuildingBooth:entertainment(c,id,1);break;case BuildingPavilion:entertainment(c,id,3);break;
    case BuildingConservatory:generic_service(c,id,WalkerTypeMusician,50,fast,false,8,false);break;
    case BuildingDanceSchool:generic_service(c,id,WalkerTypeDancer,50,middle,false,8,false);break;
    case BuildingJugglerSchool:generic_service(c,id,WalkerTypeJuggler,50,fast,false,8,false);break;
    case BuildingBullfightSchool:generic_service(c,id,WalkerTypeSenetPlayer,50,very_slow,false,8,false);break;
    case BuildingArchitectPost:generic_service(c,id,WalkerTypeArchitect,100,immediate,true,8,false);break;
    case BuildingCourthouse:generic_service(c,id,WalkerTypeMagistrate,100,immediate,true,8,false);break;
    case BuildingPoliceStation:generic_service(c,id,WalkerTypeConstable,100,immediate,true,8,false);break;
    case BuildingFirehouse:generic_service(c,id,WalkerTypeFireMarshal,100,immediate,true,8,false);break;
    case BuildingPhysician:generic_service(c,id,WalkerTypePhysician,50,fast,true,1,true);break;
    case BuildingDentist:generic_service(c,id,WalkerTypeDentist,50,fast,true,1,true);break;
    case BuildingApothecary:generic_service(c,id,WalkerTypeHerbalist,50,fast,true,1,true);break;
    case BuildingMudTower:case BuildingBrickTower:case BuildingTower:tower(c,id);break;
    case BuildingCarpentersGuild:pharaoh_guild_spawn_monument_worker(c->guild,id);break;
    case BuildingBricklayersGuild:pharaoh_guild_spawn_walker_50(c->guild,id);break;
    case BuildingStonemasonsGuild:pharaoh_guild_spawn_walker_51(c->guild,id);break;
    case BuildingArtisansGuild:pharaoh_guild_spawn_artisan(c->guild,id);break;
    case BuildingWorkCamp:pharaoh_work_camp_spawn_laborers(c->camp,id);break;
    case BuildingBarleyFarm:case BuildingFlaxFarm:case BuildingGrainFarm:case BuildingLettuceFarm:case BuildingPomegranatesFarm:case BuildingChickpeasFarm:case BuildingStoneQuarry:case BuildingLimestoneQuarry:case BuildingClayPit:case BuildingBrewery:case BuildingWeaver:case BuildingWeaponsmith:case BuildingJeweler:case BuildingPotter:case BuildingGoldMine:case BuildingGemstoneMine:case BuildingCattleRanch:case BuildingFigFarm:case BuildingPapyrusMaker:case BuildingBrickworks:case BuildingChariotMaker:case BuildingGraniteQuarry:case BuildingCopperMine:case BuildingSandstoneQuarry:case BuildingHennaFarm:case BuildingLampMaker:case BuildingPaintMaker:industry(c,id,farm_seen);break;
    case BuildingVillagePalace:case BuildingTownPalace:case BuildingTaxCollector:case BuildingTaxCollectorUp:case BuildingVillagePalaceUp:case BuildingTownPalaceUp:case BuildingCityPalace:{
        warning(b);if(valid_slot(c,id,WalkerTypeTaxCollector)||!road(c,id,50))break;
        int32_t delay=interval(percent(c,b),immediate);if(delay<0)break;
        int32_t base_id=player(c)->walker_generation_base_building_id;int32_t p=percent(c,&c->buildings[base_id]);
        if(++b->walker_spawn_delay>delay){b->walker_spawn_delay=0;if((b->building_type==BuildingTaxCollector||b->building_type==BuildingTaxCollectorUp)&&p>0){int32_t w=spawn(c,b,WalkerTypeTaxCollector,0,false);b->walker_id=(int16_t)w;home(c,w,id,8,false);}}break;}
    case BuildingMissionPost:
        if(!valid_slot(c,id,WalkerTypeMissionary)&&pharaoh_map_has_road_access(c->road,b->x,b->y,b->size)&&player(c)->population>0){player(c)->walker_generation_spawn_gate=1;if(++b->walker_spawn_delay>1)spawn_slot(c,id,WalkerTypeMissionary,&b->walker_id,1,true);}break;
    case BuildingTempleOsiris:case BuildingTempleRa:case BuildingTemplePtah:case BuildingTempleSeth:case BuildingTempleBast:case BuildingTempleComplexOsiris:case BuildingTempleComplexRa:case BuildingTempleComplexPtah:case BuildingTempleComplexSeth:case BuildingTempleComplexBast:case BuildingTempleGod5:case BuildingTempleComplexGod5:priest(c,id);break;
    case BuildingStorageYard:case BuildingStorageYardUp:storage_dispatch(c,id,false);break;
    case BuildingGranary:case BuildingGranaryUp:storage_dispatch(c,id,true);break;
    case BuildingBazaar:case BuildingBazaarUp:market(c,id,++*market_serial);break;
    case BuildingHuntingLodge:stock_gatherers(c,id);break;
    case BuildingShipwright:shipwright(c,id);break;
    case BuildingFerryLanding:ferry_boat(c,id);break;
    case BuildingDock:case BuildingDockUp:dock_slots(c,id);break;
    case BuildingTransportWharf:case BuildingWarshipWharf:{warning(b);int w=b->runtime_value_b4;if(w&&(c->walkers[w].state!=WalkerStateAlive||c->walkers[w].type!=(t==BuildingTransportWharf?0x4d:0x4e)))b->runtime_value_b4=0;(void)road(c,id,50);break;}
    case BuildingWoodCutter:case BuildingReedGatherer:gatherers(c,id,t);break;
    case BuildingScribalSchool:case BuildingLibrary:case BuildingMortuary:stocked_patrol(c,id,t);break;
    case BuildingWaterSupply:water_supply(c,id);break;
    case BuildingFishingWharf:gold_carrier(c,id);break;
    case BuildingNativeHut:case BuildingNativeMeeting:water_service(c,id,t);break;
    case BuildingRecruiter:recruiter(c,id);break;
    case BuildingNativeCrops:c->native_crops(c->user,id);break;
    case BuildingFort:c->recruit_type(c->user,id);break;
    case BuildingWaterLift:case BuildingMilitaryAcademy:case BuildingMilitaryAcademy2:case BuildingMilitaryAcademy3:warning(b);(void)road(c,id,100);break;
    default:break; /* native default: no action beyond warning reset */
    }
}
/* 0x00462180 */
void pharaoh_walker_generation_live(PharaohWalkerGenerationLive *c){
    prelude(c);bool farm_seen=false;int32_t market_serial=0;
    for(int32_t i=1;i<=*c->highest_building;i++)
        if(c->buildings[i].state==BuildingStateInUse)pass(c,i,&farm_seen,&market_serial);
    (void)c->time_get_time(c->user);
    if(*c->reset_player_flag)player(c)->osiris_double_farm_yield=0;
}
