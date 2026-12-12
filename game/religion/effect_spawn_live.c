#include "pharaoh/religion/effect_spawn_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
static uint32_t step(uint32_t x){return (x>>1)|((((x>>4)^x)&1u)<<30);}
void pharaoh_effect_spawn_live(const PharaohEffectSpawnLive *c,int32_t selector)
{
    *c->effect_selector=selector;int32_t count=0,last=*c->highest_building_id;
    for(int32_t i=1;i<=last;i++){
        if(c->eligible(c->user,i))count++;
        last=*c->highest_building_id;
    }
    if(count<=0)return;
    const PharaohRandomGeneratorContext *r=c->random;PharaohRandomGeneratorValues *v=r->values;
    r->pool[*r->pool_index]=v->random_1_7_bit;
    ++*r->pool_index;if(*r->pool_index>=100)*r->pool_index=0;
    uint32_t a=v->seed_1,b=v->seed_2;
    for(int j=0;j<31;j++){a=step(a);b=step(b);}
    v->seed_1=a;v->random_1_3_bit=a&7;v->random_2_15_bit=b&0x7fff;
    v->random_1_15_bit=a&0x7fff;v->random_2_7_bit=b&0x7f;
    int32_t target=(int32_t)((a&0x7fff)%(uint32_t)count)+1;
    v->random_1_7_bit=a&0x7f;v->seed_2=b;v->random_2_3_bit=b&7;
    int32_t seen=0;
    for(int32_t i=1;i<=last;i++){
        if(c->eligible(c->user,i)&&++seen==target){
            const PharaohBuildingTypeRecord *building=&c->buildings[i];
            pharaoh_map_road_exists_within_distance(c->road,building->road_access_x,building->road_access_y,1,6);
            int32_t id=pharaoh_walker_create(c->create,(uint8_t)*c->current_player,WalkerTypeMummy,*c->road->result_x,*c->road->result_y,0);
            PharaohWalkerQueryRecord *w=&c->create->walkers[id];w->building_id=(int16_t)i;w->action_state=MummyActionRoaming;w->wait_ticks=0;
            pharaoh_walker_patrol_set_target(c->god,id);w->roam_length=0;return;
        }
        last=*c->highest_building_id;
    }
}
