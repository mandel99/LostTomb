#include "pharaoh/walker/target_extensions.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/building/building_type_ids.h"
#include <stddef.h>
#include "pharaoh/scenario/player_record.h"
_Static_assert(offsetof(PharaohBuildingTypeRecord, money_value)==0xb8,"building money layout");
_Static_assert(offsetof(PharaohBuildingTypeRecord, health_distance_4)==0xf4,"health layout");
int32_t pharaoh_criminal_find_target(const PharaohCriminalTargetLive *c,int32_t walker)
{
    const PharaohScenarioPlayerRuntime *p=(const PharaohScenarioPlayerRuntime *)(const void *)c->players+*c->current_player;
    *c->count=0;
    int mansion=p->personal_savings>0, treasury=p->treasury>0;
    if(!mansion&&!treasury) return 0;
    for(int32_t id=1;id<4000;++id) {
        PharaohBuildingTypeRecord *b=&c->buildings[id];
        if(!b->state||!pharaoh_building_has_special_service_kind(c->buildings,id)) continue;
        if(pharaoh_building_is_mansion(c->buildings,id)&&!mansion) continue;
        if(pharaoh_building_stores_treasury_funds(c->buildings,id)&&!treasury) continue;
        if((int32_t)b->money_value<=0) continue;
        int32_t tile=*c->grid_origin+b->road_access_x+b->road_access_y*228;
        int32_t n=*c->count;
        c->building_ids[n]=id; *c->count=n+1; c->tiles[n]=tile;
    }
    if(*c->count) {
        int32_t n=pharaoh_walker_route_to_closest(c->route,walker,c->tiles,*c->count);
        if(n>0) return c->building_ids[n-1];
    }
    return 0;
}
void pharaoh_city_health_sweep(const PharaohCityHealthSweepLive *c,int32_t rate)
{
    if(rate<3) rate=3; else if(rate>9) rate=9;
    int32_t highest=*c->highest;
    for(int32_t id=1;id<=highest;++id) {
        PharaohBuildingTypeRecord *b=&c->buildings[id];
        if(!b->house_size) continue;
        b->house_malaria_risk=(int32_t)((uint32_t)b->house_malaria_risk+(uint32_t)(5000/(int32_t)((uint32_t)b->health_distance_4+1u)));
        b->house_plague_risk=(int32_t)((uint32_t)b->house_plague_risk+(uint32_t)(5000/(int32_t)((uint32_t)b->health_distance_4+1u)));
        int32_t cap=(int32_t)((uint32_t)b->health_distance_4*3u);
        uint8_t *v=&b->house_water_service;
        if(cap<(int32_t)*v) *v=(uint8_t)cap;
    }
    for(int32_t id=1;id<2000;++id) {
        PharaohWalkerQueryRecord *w=&c->walkers[id];
        if(!w->state) continue;
        if(w->type==WalkerTypeFish) pharaoh_walker_detach_from_tile(c->tile_chain,id);
        else if(w->type==WalkerTypeFishingBoat&&(w->action_state==FishingBoatActionSailing||w->action_state==FishingBoatActionFishing)) {
            w->wait_ticks=0; w->action_state=FishingBoatActionReturning; w->destination_x=w->source_x; w->destination_y=w->source_y;
            pharaoh_walker_detach_slot_link(c->walkers,c->slot_walkers,id);
        }
    }
    *c->countdown=rate*816; *c->interval=rate*816;
    pharaoh_building_adjust_active_rating_004e8e80(c->buildings,-15);
}
void pharaoh_walker_choose_random_action(const PharaohWalkerRandomActionLive *c,int32_t walker)
{
    uint8_t action=c->walkers[walker].action_state;
    uint32_t threshold=action==8?50u:action==19?90u:25u;
    const PharaohRandomGeneratorContext *r=c->random;
    PharaohRandomGeneratorValues *v=r->values;
    r->pool[*r->pool_index]=v->random_1_7_bit;
    *r->pool_index=(int32_t)((uint32_t)*r->pool_index+1u);
    if(*r->pool_index>=100) *r->pool_index=0;
    uint32_t a=v->seed_1,b=v->seed_2;
    for(int i=0;i<31;++i) {
        a=(a>>1)|(((a^(a>>4))&1u)<<30);
        b=(b>>1)|(((b^(b>>4))&1u)<<30);
    }
    v->seed_1=a; v->random_1_3_bit=a&7u; v->seed_2=b;
    v->random_2_15_bit=b&0x7fffu; v->random_1_15_bit=a&0x7fffu;
    v->random_2_7_bit=b&127u; v->random_2_3_bit=b&7u; v->random_1_7_bit=a&127u;
    c->apply(walker,c->actions[v->random_1_15_bit%100u<threshold?0:1]);
}
int32_t pharaoh_laborer_find_priority_job(const PharaohLaborerPriorityLive *c,int32_t x,int32_t y,int32_t w)
{
    PharaohLaborerDispatchContext *d=c->dispatch;
    PharaohMonumentLaborerContext *m=d->monuments;
    int32_t n=c->pyramid(x,y,w); if(n) return n;
    int16_t stage=((const PharaohScenarioPlayerRuntime *)(const void *)d->players+*d->current_player)->sphinx_stage;
    n=pharaoh_sphinx_find_work_for_walker(d->sphinx_entries,stage,m->buildings,m->walkers,w); if(n) return n;
    n=pharaoh_laborer_find_obelisk_job(d->jobs,w); if(n) return n;
    n=pharaoh_sun_temple_find_work_for_laborer(m,w); if(n) return n;
    n=pharaoh_library_find_building_for_walker(d->library,m->buildings,x,y,w,d->library_check); if(n) return n;
    n=pharaoh_abu_simbel_find_work_for_laborer(m,w); if(n) return n;
    n=pharaoh_lighthouse_find_building_for_walker(d->lighthouse,m->buildings,x,y,w,d->lighthouse_check); if(n) return n;
    for(int i=0;i<4;++i) { n=c->tomb[i](m->tombs[i]->self,x,y,w); if(n) return n; }
    n=pharaoh_caesareum_find_building_for_walker(d->caesareum,m->buildings,x,y,w,d->caesareum_check); if(n) return n;
    return pharaoh_mausoleum_find_work_for_walker(m,w);
}
#include "pharaoh/walker/cross_country_setup.h"
uint32_t pharaoh_pyramid_retarget_worker(const PharaohPyramidRetargetLive *c,int32_t walker)
{
    PharaohWalkerQueryRecord *w=&c->walkers[walker];
    int32_t id=w->entertainment_building_id;
    PharaohBuildingTypeRecord *b=&c->buildings[id];
    uint32_t eax=(uint32_t)id*264u;
    if(b->building_type!=BuildingPyramid||b->pyramid_work_phase<=1) return eax&0xffffff00u;
    int32_t x,y=walker;
    eax=c->find_level_tile_eax(c->pyramid,id-b->subtype,&x,&y,1);
    if(!(uint8_t)eax) return eax;
    w->destination_x=(int16_t)x; w->destination_y=(int16_t)y;
    pharaoh_walker_cross_country_setup(w,w->cross_country_x,w->cross_country_y,w->destination_x*15,(int16_t)y*15,0);
    w->roam_length=0;
    int16_t dest=c->building_grid[(int32_t)((uint32_t)*c->origin+(uint32_t)y*228u+(uint32_t)x)];
    w->entertainment_building_id=dest;
    c->buildings[dest].pyramid_worker_id_64=(int16_t)walker;
    return ((uint32_t)(int32_t)dest&0xffffff00u)|1u;
}
