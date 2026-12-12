#include "pharaoh/walker/random_destination_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/map/terrain_flags.h"
#include "pharaoh/walker/walker_type_ids.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,reserved_140)==0x140,"walker fields");
static void store32(uint8_t *p,uint32_t v) {for(unsigned i=0;i<4;i++) p[i]=(uint8_t)(v>>(i*8));}
static void advance_random_pair(const PharaohRandomGeneratorContext *c) {
    PharaohRandomGeneratorValues *r=c->values;
    c->pool[*c->pool_index]=r->random_1_7_bit;
    int32_t next=(int32_t)((uint32_t)*c->pool_index+1u);
    *c->pool_index=next>=100?0:next;
    uint32_t a=r->seed_1,b=r->seed_2;
    for(int i=0;i<31;i++) {
        a=(a>>1)|(((a^(a>>4))&1u)<<30);
        b=(b>>1)|(((b^(b>>4))&1u)<<30);
    }
    r->seed_1=a;r->seed_2=b;
    r->random_1_3_bit=a&7;r->random_2_15_bit=b&0x7fff;r->random_2_3_bit=b&7;
    r->random_1_15_bit=a&0x7fff;r->random_1_7_bit=a&127;r->random_2_7_bit=b&127;
}
uint32_t pharaoh_walker_random_destination_live(const PharaohRandomDestinationContext *c,int32_t id,uint32_t action) {
    PharaohWalkerQueryRecord *w=&c->walkers[id];
    PharaohRandomGeneratorValues *r=c->random.values;
    w->action_state=(uint8_t)action;
    if(action==19) store32(w->reserved_140+4,11);
    advance_random_pair(&c->random);
    uint32_t a=r->seed_1;
    uint32_t result = 0; /* every path assigns it; silences C4701 */
    if(action!=19) {
        result=r->random_1_15_bit/100;
        w->wait_ticks=(int16_t)(r->random_1_15_bit%100+250);
        store32(w->reserved_140+4,12);
    } else {
        /* Original EXE tables 005E4E80 / 005E4EA0. */
        static const int32_t offsets[8]={-228,-227,1,229,228,227,-1,-229};
        static const int16_t dx[8]={0,1,1,1,0,-1,-1,-1},dy[8]={-1,-1,0,1,1,1,0,-1};
        unsigned dir=a&7,i;
        for(i=0;i<8;i++,dir=(dir+1)&7) {
            uint32_t terrain=c->terrain[w->grid_offset+offsets[dir]];
            if((terrain&TerrainFlagWater)&&!(terrain&0x80000u)) {
                w->destination_x=(int16_t)(w->x+dx[dir]);w->destination_y=(int16_t)(w->y+dy[dir]);
                result=(uint16_t)w->destination_y;break;
            }
        }
        if(i==8) {
            int32_t x=id,y=(int32_t)action;
            int32_t found=pharaoh_map_ring_actor_search(c->search,w->x,w->y,0,0,4,&x,&y,5,id);
            if(!found) {w->destination_x=w->x;w->destination_y=w->y;result=(uint16_t)w->x;}
            else {w->destination_x=(int16_t)x;w->destination_y=(int16_t)y;result=((uint32_t)found&0xffff0000u)|(uint16_t)y;}
        }
    }
    store32(w->reserved_140+8,0);return result;
}
#include "pharaoh/walker/cross_country_setup.h"
#include "pharaoh/walker/walker_state_ids.h"
void pharaoh_flood_spawn_effects_live(const PharaohFloodEffectsContext *c,int32_t x,int32_t y,int32_t generate) {
    if(!*c->suppressed) {
        for(int i=0;i<8;i++) {
            int32_t sx=c->spawn_x[i];
            if(sx<=0) continue;
            advance_random_pair(&c->random);
            int32_t id=pharaoh_walker_create(c->create,1,WalkerTypeSeagulls,sx,c->spawn_y[i],0);
            c->walkers[id].animation_frame=(uint8_t)(pharaoh_crt_random_next(c->crt_random)&31);
            uint32_t phase=pharaoh_crt_random_next(c->crt_random);
            PharaohWalkerQueryRecord *w=&c->walkers[*c->current_walker];
            c->walkers[id].progress_on_tile=(int8_t)(phase&7);
            pharaoh_walker_cross_country_setup(w,w->cross_country_x,w->cross_country_y,w->destination_x*15,w->destination_y*15,0);
        }
    }
    if(generate && (*c->suppressed || *c->scenario_flag)) {
        for(int32_t i=1;i<2000;i++) if(c->walkers[i].state && c->walkers[i].type==WalkerTypeFlotsam) pharaoh_walker_delete(c->lifecycle,i);
        static const uint8_t variants[20]={3,1,3,2,1,3,2,3,2,1,3,3,2,3,3,3,1,2,0,1};
        static const int16_t ticks[20]={10,50,100,130,200,250,400,430,500,600,70,750,820,830,900,980,1010,1030,1200,1300};
        for(int i=0;i<20;i++) {
            int32_t id=pharaoh_walker_create(c->create,1,WalkerTypeFlotsam,x,y,0);
            c->walkers[id].action_state=8;
            c->walkers[id].counting_action_00b=variants[i];
            c->walkers[id].wait_ticks=ticks[i];
        }
    }
}
static int32_t add32(int32_t a,int32_t b) {return (int32_t)((uint32_t)a+(uint32_t)b);}
void pharaoh_locust_event_start_live(const PharaohLocustEventContext *c) {
    if(*c->countdown!=-1) return;
    int32_t month=c->previous_flood_month(c->user_data);
    if(month!=add32(*c->current_month,2)) {
        month=c->previous_flood_month(c->user_data);
        if(month!=add32(*c->current_month,-10)) return;
    }
    *c->countdown=2632;
    for(int32_t i=1;i<=*c->highest_building;i++) {
        if(!(uint8_t)pharaoh_building_is_farm(c->buildings,i)) continue;
        PharaohBuildingTypeRecord *b=&c->buildings[i];
        for(int j=0;j<9;j++) {
            advance_random_pair(&c->random);
            int32_t width=*c->map_width; /* native valid maps have width >= 4 */
            int32_t offset=(int32_t)c->random.values->random_1_15_bit%(width/4);
            int32_t x=add32((int32_t)((uint32_t)width*7u)/8,-offset);
            int32_t y=add32((int32_t)((uint32_t)width*3u)/8,-offset);
            int32_t id=pharaoh_walker_create(c->create,(uint8_t)*c->current_player,WalkerTypeLocust,x,y,0);
            b->immigrant_walker_id=(int16_t)id;
            PharaohWalkerQueryRecord *w=&c->walkers[id];
            w->action_state=LocustActionApproach;w->related_building_id_5c=(int16_t)i;
            advance_random_pair(&c->random);
            w->wait_ticks=(int16_t)(c->random.values->random_1_15_bit%300);
            w->reserved_062[2]=0;w->terrain_usage=11;
            w->destination_x=(int16_t)(b->x+j/3);w->destination_y=(int16_t)(b->y+j%3);
        }
        if(b->num_workers>0) {
            b->runtime_value_a7=0;b->num_workers=0;
            int32_t id=b->runtime_value_b4;
            if(id) {
                PharaohWalkerQueryRecord *w=&c->walkers[id];
                if(w->state!=WalkerStateDead && w->type==WalkerTypeLaborer) {w->state=2;pharaoh_walker_detach_from_tile(c->tile_chain,id);}
                b->runtime_value_b4=0;
            }
        }
    }
    if(pharaoh_digital_sound_stream_is_playing(c->sound,0,c->sound_ops)) pharaoh_digital_sound_stream_close(c->sound,0,c->sound_ops);
    *c->ambient_flag=1;
    if(pharaoh_digital_sound_stream_is_playing(c->sound,2,c->sound_ops)) pharaoh_digital_sound_stream_close(c->sound,2,c->sound_ops);
    (void)pharaoh_digital_sound_stream_play(c->sound,"audio\\ambient\\locusts.mp3",2,1,c->sound_ops);
}
