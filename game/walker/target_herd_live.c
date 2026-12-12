#include "pharaoh/walker/target_herd_live.h"
#include "pharaoh/walker/walker_action_ids.h"
_Static_assert(sizeof(PharaohWalkerQueryRecord)==0x184,"walker stride");
_Static_assert(offsetof(PharaohWalkerQueryRecord,wait_ticks_next_target)==0x80,"target timer");
_Static_assert(offsetof(PharaohWalkerTypeProperties,missile_range)==0x18,"property offset");
int32_t pharaoh_walker_check_target_live(const PharaohWalkerTargetLive *c,int32_t id){
    if(*c->enabled<=0)return 0;
    PharaohWalkerQueryRecord *w=&c->walkers[id];
    if(w->action_state==WalkerActionFighting||w->action_state==WalkerActionDying||w->cross_country_terrain_timer)return 0;
    w->wait_ticks_next_target=(uint8_t)(w->wait_ticks_next_target+1u);
    if(w->wait_ticks_next_target<40)return 0;
    w->wait_ticks_next_target=0;
    if(c->find_target(c->user,id,c->properties[w->type].missile_range)<=0)return 0;
    if(*c->distance>10)return 0;
    w->action_state=10;w->destination_x=w->x;w->destination_y=w->y;
    return 1;
}
static void record_random(const PharaohRandomGeneratorContext *r,uint32_t value){
    int32_t i=*r->pool_index;r->pool[i]=value;
    i=(int32_t)((uint32_t)i+1u);*r->pool_index=i;
    if(i>=100)*r->pool_index=0;
}
static uint32_t lfsr31(uint32_t x){
    for(int i=0;i<31;++i)x=(x>>1)|(((x^(x>>4))&1u)<<30);
    return x;
}
static int32_t approach(const PharaohHerdActionLive *c,PharaohWalkerQueryRecord *w,int32_t id,int32_t rings,uint32_t action){
    int32_t x,y;return pharaoh_map_ring_actor_state_search(c->search,w->x,w->y,3,c->approach_kinds,0,&x,&y,rings,id,action,c->search_result_y);
}
static int32_t herd(const PharaohHerdActionLive *c,PharaohWalkerQueryRecord *w,int32_t id,int32_t rings){
    int32_t x,y;return pharaoh_map_ring_actor_search(c->search,w->x,w->y,4,c->herd_kinds,0,&x,&y,rings,id);
}
uint8_t pharaoh_walker_herd_action_live(const PharaohHerdActionLive *c,int32_t id){
    PharaohWalkerQueryRecord *w=&c->walkers[id];
    if(!(uint8_t)WalkerTypeIsHerdAnimal(w->type)||!w->state||w->action_state==AnimalActionKilled||w->action_state==WalkerActionDying)return 0;
    if(w->action_state==AnimalActionFleeing||w->action_state==AnimalActionFleeingAlt)return 1;
    pharaoh_crt_random_seed(c->crt_random,c->milliseconds(c->user));
    int32_t other=approach(c,w,id,1,16);
    PharaohRandomGeneratorValues *v=c->random.values;
    if(other){
        pharaoh_walker_detach_slot_link(c->walkers,c->slot_walkers,id);
        if(w->action_state!=AnimalActionAlert&&w->action_state!=AnimalActionAlertAlt){w->action_state=AnimalActionAlertAlt;w->reserved_092[0]=0;return 1;}
        w->action_state=AnimalActionFleeing;
        record_random(&c->random,v->random_1_7_bit);
        uint32_t a=lfsr31(v->seed_1),b=lfsr31(v->seed_2);
        int16_t target_x=(int16_t)((uint16_t)c->walkers[other].destination_x+(a&3u)-2u);
        int32_t index=*c->random.pool_index;
        c->random.pool[index]=a&127u;
        w->destination_x=target_x;
        index=(int32_t)((uint32_t)index+1u);*c->random.pool_index=index;
        if(index>=100)*c->random.pool_index=0;
        a=lfsr31(a);b=lfsr31(b);
        v->seed_1=a;v->random_1_3_bit=a&7u;v->seed_2=b;v->random_2_15_bit=b&32767u;
        v->random_1_15_bit=a&32767u;v->random_2_3_bit=b&7u;
        w->destination_y=(int16_t)((uint16_t)c->walkers[other].destination_y+(a&3u)-2u);
        v->random_1_7_bit=a&127u;v->random_2_7_bit=b&127u;
        return 1;
    }
    if(w->action_state!=AnimalActionAlert){
        if(approach(c,w,id,3,AnimalActionAlert)){w->action_state=AnimalActionAlertAlt;w->reserved_092[0]=0;return 1;}
        if(herd(c,w,id,6)){w->action_state=AnimalActionAlert;w->reserved_092[0]=0;return 1;}
        return 0;
    }
    other=herd(c,w,id,2);
    if(other){
        record_random(&c->random,v->random_1_7_bit);
        uint32_t a=lfsr31(v->seed_1),b=lfsr31(v->seed_2);
        v->seed_1=a;v->random_1_3_bit=a&7u;v->seed_2=b;v->random_2_15_bit=b&32767u;
        v->random_1_15_bit=a&32767u;v->random_1_7_bit=a&127u;v->random_2_7_bit=b&127u;v->random_2_3_bit=b&7u;
        int16_t x,y;
        if(!(a&3u)&&c->find_meeting_tile(c->user,w->x,w->y,c->walkers[other].x,c->walkers[other].y,&x,&y)){
            w->destination_x=x;w->destination_y=y;w->action_state=AnimalActionFleeing;return 1;
        }
    }
    if(w->action_state==AnimalActionAlert||w->action_state==AnimalActionAlertAlt){
        w->reserved_092[0]=(uint8_t)(w->reserved_092[0]+1u);
        if(w->reserved_092[0]>20){pharaoh_walker_detach_slot_link(c->walkers,c->slot_walkers,id);w->action_state=AnimalActionIdle;}
    }
    return 0;
}
