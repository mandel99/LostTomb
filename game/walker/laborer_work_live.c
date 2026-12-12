#include "pharaoh/walker/laborer_work_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/building/building_state_ids.h"
#include "pharaoh/simulation/flood_state_ids.h"
_Static_assert(sizeof(PharaohBuildingTypeRecord)==0x108 &&
    offsetof(PharaohBuildingTypeRecord,runtime_value_b4)==0xb4 &&
    offsetof(PharaohBuildingTypeRecord,runtime_value_a7)==0xa7 &&
    offsetof(PharaohBuildingTypeRecord,pyramid_work_phase)==0x55,
    "building layout");
static int32_t distance(const PharaohLaborerWorkLive *c,int32_t walker,int32_t building)
{
    const PharaohWalkerQueryRecord *w=&c->walkers[walker];
    const PharaohBuildingTypeRecord *b=&c->buildings[building];
    int32_t dx=(int32_t)w->x-b->x,dy=(int32_t)w->y-b->y;
    if(dx<0)dx=-dx;
    if(dy<0)dy=-dy;
    *c->distance_dx=dx;*c->distance_dy=dy;
    return dx>dy?dx:dy;
}
static PharaohLaborerWorkCheck work_check(const PharaohLaborerWorkOperations *o,int16_t type)
{
    switch(type) {
    case 0xd5:return o->sun_temple;
    case 0xe3:return o->caesareum;
    case 0xe4:return o->lighthouse;
    case 0xe1:return o->library;
    case 0xde:return o->mausoleum;
    case 0xe5:return o->tomb_e5;
    case 0xea:return o->tomb_ea;
    case 0xeb:return o->tomb_eb;
    case 0xec:return o->tomb_ec;
    default:return 0;
    }
}
static void collect_farms(const PharaohLaborerWorkLive *c,int32_t walker)
{
    const PharaohLaborerWorkOperations *o=c->ops;void *u=o->user_data;
    for(int32_t i=1;i<=*c->highest_building;++i) {
        PharaohBuildingTypeRecord *b=&c->buildings[i];
        if(b->state!=BuildingStateInUse || !o->is_farm(u,i) || !o->active_occupant(u,i) ||
            b->runtime_value_b4!=0 || o->resource_permitted(u,i)!=0 ||
            b->distance_from_entry==0 || !o->road_access(u,b->x,b->y,b->size)) continue;
        if(distance(c,walker,i)>40 || *c->locust_countdown>0 || b->runtime_value_a7>=48) continue;
        int32_t count=*c->candidate_count;
        c->candidate_ids[count]=(int16_t)i;
        *c->candidate_count=count+1;
        /* Native saturates at 499, retaining a spare final slot. */
        if(*c->candidate_count>=500)*c->candidate_count=499;
    }
}
static void collect_monuments(const PharaohLaborerWorkLive *c,int32_t walker,int32_t *masons)
{
    const PharaohLaborerWorkOperations *o=c->ops;void *u=o->user_data;
    for(int32_t i=1;i<=*c->highest_building;++i) {
        PharaohBuildingTypeRecord *b=&c->buildings[i];
        if(b->state!=BuildingStateInUse)continue;
        int32_t mason=0;uint8_t eligible=0;
        if(b->building_type==BuildingPyramid) {
            if(b->pyramid_work_phase<=1) {
                mason=o->waiting_mason(u,i,0);eligible=(uint8_t)(mason!=0);
            }else{
                int32_t x,y;eligible=o->level_tile(u,i,&x,&y,1);
            }
            int32_t count=*c->candidate_count;
            if(eligible && count<500) {
                c->candidate_ids[count]=(int16_t)i;masons[count]=mason;*c->candidate_count=count+1;
            }
            i+=(*c->pyramid_style==5?c->mastaba_parts:c->pyramid_parts)[b->pyramid_size_variant]-1;
        }else{
            PharaohLaborerWorkCheck fn=work_check(o,b->building_type);
            if(fn && fn(u,i,walker,0)) {
                int32_t count=*c->candidate_count;
                if(count<500){c->candidate_ids[count]=(int16_t)i;masons[count]=0;*c->candidate_count=count+1;}
            }
        }
    }
}
static void assign(const PharaohLaborerWorkLive *c,int32_t walker,int32_t building,int32_t mason)
{
    const PharaohLaborerWorkOperations *o=c->ops;void *u=o->user_data;
    PharaohWalkerQueryRecord *w=&c->walkers[walker];
    PharaohBuildingTypeRecord *b=&c->buildings[building];
    if(o->is_farm(u,building)) {
        if(!o->road_nearby(u,b->x,b->y,b->size,2)){w->state=2;return;}
        int16_t x=(int16_t)*c->result_x;
        b->runtime_value_b4=(int16_t)walker;
        int32_t current=*c->current_walker;
        w->entertainment_building_id=(int16_t)building;w->action_state=LaborerActionGoingToFarm;
        w->destination_x=x;
        /* Native writes Y through the global current walker, not the argument. */
        c->walkers[current].destination_y=(int16_t)*c->result_y;w->roam_length=0;
        return;
    }
    if(b->building_type==BuildingPyramid) {
        if(b->pyramid_work_phase>1) {
            w->entertainment_building_id=(int16_t)building;w->leading_walker_id=0;
            w->action_state=LaborerActionHaulingToPyramid;w->wait_ticks=0;
            (void)o->pyramid_target(u,walker,building);return;
        }
        PharaohWalkerQueryRecord *m=&c->walkers[mason];
        uint8_t pending=o->pending_piece(u,c->building_grid[m->grid_offset]);
        /* 004BF671 reads walker +0x20, not the building index. */
        int32_t style=*c->pyramid_style;
        int32_t resource=pending?((style==2||style==5)?12:24):style==3?24:style==5?12:25;
        int32_t storage=o->storage_source(u,building,resource,1);
        if(!storage){w->state=2;return;}
        w->carrier_stock_index=(uint8_t)resource;w->destination_payload_074=0;
        w->entertainment_building_id=(int16_t)storage;w->leading_walker_id=(int16_t)building;
        int16_t x=(int16_t)*c->result_x;w->action_state=LaborerActionGoingToStorage;w->wait_ticks=0;
        w->destination_x=x;w->destination_y=(int16_t)*c->result_y;w->roam_length=0;
        o->detach_slot(u,walker);m->leading_walker_id=(int16_t)walker;return;
    }
    PharaohLaborerWorkCheck fn=work_check(o,b->building_type);
    if(fn && !fn(u,building,walker,1))w->state=2;
}
/* 0x004BEEB0 */
void pharaoh_laborer_find_work_live(const PharaohLaborerWorkLive *c,int32_t walker)
{
    const PharaohLaborerWorkOperations *o=c->ops;void *u=o->user_data;
    for(;;) {
        int32_t masons[500]={0}; /* farm candidates do not consume the native uninitialized local. */
        *c->candidate_count=0;
        int32_t flood=*c->flood_state;
        if(flood!=FloodStateImminent && flood!=FloodStateRising && flood!=FloodStateCrest && *c->highest_building>=1)collect_farms(c,walker);
        if(*c->candidate_count==0)collect_monuments(c,walker,masons);
        if(*c->candidate_count<=0){c->walkers[walker].state=2;break;}
        int32_t best=0,best_mason=0,best_distance=10000;
        uint8_t retry=0;
        *c->candidate_cursor=0;
        while(*c->candidate_cursor<*c->candidate_count) {
            int32_t i=*c->candidate_cursor;
            int32_t id=c->candidate_ids[i],mason=masons[i];
            *c->candidate_cursor=i+1;
            PharaohBuildingTypeRecord *b=&c->buildings[id];
            PharaohWalkerQueryRecord *w=&c->walkers[walker];
            int32_t d=distance(c,walker,id);
            if(o->is_farm(u,id))d+=b->runtime_value_a7;
            if(d>=best_distance)continue;
            if(o->is_farm(u,id) && !o->route_exists(u,w->x,w->y,b->road_access_x,b->road_access_y)) {
                b->runtime_value_b4=-1;retry=1;continue;
            }
            best_distance=d;best=id;best_mason=mason;
        }
        if(best){assign(c,walker,best,best_mason);break;}
        if(!retry){c->walkers[walker].state=2;break;}
    }
    for(int32_t i=1;i<=*c->highest_building;++i) {
        PharaohBuildingTypeRecord *b=&c->buildings[i];
        if(b->state==BuildingStateInUse && o->is_farm(u,i) && b->runtime_value_b4<0)b->runtime_value_b4=0;
    }
}
