#include "pharaoh/walker/navigation_live2.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/map/terrain_queries.h"
#include "pharaoh/core/percentage_adjust.h"
#include <stddef.h>
#include "pharaoh/walker/walker_state_ids.h"
_Static_assert(sizeof(PharaohWalkerQueryRecord)==0x184 && sizeof(PharaohBuildingTypeRecord)==0x108,"native records");
static uint8_t *bytes(void *p){return (uint8_t *)p;}
static int32_t get32(const uint8_t *p){return (int32_t)((uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24));}
static void put32(uint8_t *p,int32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)((uint32_t)v>>(8*i));}
static int16_t get16(const uint8_t *p){return (int16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));}
static void turn(uint8_t *p){*p=(uint8_t)(*p+2);if(*p>6)*p=0;}
static int32_t probe(PharaohWalkerNavigationLive2 *c,PharaohBuildingTypeRecord *b,uint8_t dir,int32_t n){
    int32_t x=b->x,y=b->y;
    switch(dir){case 0:y-=n;break;case 2:x+=n;break;case 4:y+=n;break;case 6:x-=n;break;default:break;}
    if(x<0)x=0;
    if(y<0)y=0;
    if(x>=*c->width)x=*c->width-1;
    if(y>=*c->height)y=*c->height-1;
    return pharaoh_map_find_unmarked_tile_within_radius(c->marks,*c->origin,*c->width,*c->height,x,y,1,6,c->result_tile,c->result_x,c->result_y);
}
int32_t pharaoh_walker_find_roam_tile(PharaohWalkerNavigationLive2 *c,int32_t id){
    PharaohBuildingTypeRecord *b=&c->buildings[c->walkers[id].building_id];
    uint8_t *dir=bytes(b)+0x34;
    if(probe(c,b,*dir,8)){turn(dir);return 1;}
    for(int i=0;i<4;i++){uint8_t old=*dir;turn(dir);if(probe(c,b,old,3))return 1;}
    return 0;
}
static int32_t delta(int32_t a,int32_t b){return a>b?(int32_t)((uint32_t)a-(uint32_t)b):(int32_t)((uint32_t)b-(uint32_t)a);}
int32_t pharaoh_walker_find_nearest_enemy_candidate(PharaohWalkerNavigationLive2 *c,int32_t x,int32_t y,int32_t radius,int32_t id){
    int32_t group=c->walkers[id].formation_id_60,best=0;
    *c->best_distance=10000;
    for(int32_t i=1;i<2000;i++){
        PharaohWalkerQueryRecord *w=&c->walkers[i];
        if(w->state!=WalkerStateAlive||w->action_state==WalkerActionDying)continue;
        uint8_t t=w->type;
        if(!((t>=0x2b&&t<=0x39)||t==99||(uint8_t)WalkerTypeIsDangerousAnimal(t))&&!(w->type==WalkerTypeIndigenousNative&&w->action_state==IndigenousNativeActionGoingToAlert))continue;
        int32_t dx=delta(x,w->x),dy=delta(y,w->y);*c->distance_x=dx;*c->distance_y=dy;
        int32_t d=dx>=dy?dx:dy;
        int32_t target=get32(c->formation_targets+group*0x90);
        if(target>0&&w->formation_id_60!=target)continue; /* native type pointer +0x56 = record +0x60 */
        if(d>radius)continue;
        if(get16(bytes(w)+0x84)!=0)d=(int32_t)((uint32_t)d*2u);
        if(d<*c->best_distance){*c->best_distance=d;best=i;}
    }
    return best;
}
static int32_t tick(PharaohWalkerQueryRecord *w){int32_t n=(int32_t)((uint32_t)get32(bytes(w)+0x138)+1u);put32(bytes(w)+0x138,n);return n;}
void pharaoh_walker_update_boat_speed(PharaohWalkerNavigationLive2 *c,int32_t id,int32_t timed){
    PharaohWalkerQueryRecord *w=&c->walkers[id];
    if(w->x==w->destination_x&&w->y==w->destination_y&&w->direction==WalkerDirectionArrived)return;
    switch(w->transport_state_154){
    case 0:{
        if(timed){
            if(tick(w)>=c->models[w->type].active_move_call_limit){put32(bytes(w)+0x138,0);w->transport_state_154=2;return;}
            if(w->previous_direction!=w->direction)w->combat_action_counter_134=0;
            if(w->x!=w->ship_landing_x||w->y!=w->ship_landing_y){w->ship_landing_x=w->x;w->ship_landing_y=w->y;w->combat_action_counter_134=(int32_t)((uint32_t)w->combat_action_counter_134+1u);}
            if(w->combat_action_counter_134>=c->models[w->type].fast_run_tile_limit){c->move(c->user_data,id,c->models[w->type].speed);return;}
        }
        int32_t speed=(int32_t)((uint32_t)c->models[w->type].speed*2u);c->move(c->user_data,id,speed>=18?18:speed);return;}
    case 1:
        c->move(c->user_data,id,pharaoh_adjust_by_percentage(c->models[w->type].speed,40));
        if(tick(w)>=200){put32(bytes(w)+0x138,0);w->transport_state_154=0;}return;
    case 2:if(tick(w)>=200){put32(bytes(w)+0x138,0);w->transport_state_154=1;}return;
    default:return;
    }
}
