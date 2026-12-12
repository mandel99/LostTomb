#include "pharaoh/walker/hunter_target_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/building/type_queries.h"
_Static_assert(sizeof(PharaohHunterRule)==48,"rule stride");
_Static_assert(sizeof(PharaohWalkerQueryRecord)==388,"walker stride");
_Static_assert(offsetof(PharaohWalkerQueryRecord,reserved_06b)==0x6b,"delay offset");
/* 004EAEC0: native type predicate subtracts 0x52, then sets AL only. */
uint32_t pharaoh_walker_hunter_target_live(PharaohHunterTargetContext *c,int32_t id){
    PharaohWalkerQueryRecord *w=&c->walkers[id];
    uint32_t upper=((uint32_t)w->type-0x52u)&~255u;
    if(!(uint8_t)WalkerTypeIsDangerousAnimal(w->type))return upper;
    if(!w->state||w->action_state==AnimalActionKilled||w->action_state==WalkerActionDying||w->action_state==WalkerActionFighting||w->action_state==PredatorActionFollowing)return upper;
    uint8_t tick=(uint8_t)(w->reserved_06b+1u);w->reserved_06b=tick;
    int32_t rule=(int32_t)*c->difficulty+(int32_t)(*c->mode&255u)*2;
    if((int32_t)tick<c->rules[rule].delay)return ((uint32_t)rule*48u)&~255u;
    int32_t radius=c->rules[rule].radius;w->reserved_06b=0;
    pharaoh_crt_random_seed(c->random,c->time_ms(c->user));
    int32_t x,y;
    int32_t target=pharaoh_map_spiral_callback_search(c->search,w->x,w->y,&x,&y,radius,(uint32_t)id,c->callback);
    if(!target)return 0;
    w->destination_x=c->walkers[target].x;w->destination_y=c->walkers[target].y;
    w->action_state=PredatorActionFollowing;w->wait_ticks=(int16_t)((uint32_t)radius*18u);w->hunter_prey_id=(int16_t)target;
    return ((uint32_t)target&~255u)|1u;
}
