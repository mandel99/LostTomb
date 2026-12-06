#include "pharaoh/walker/water_destination_live.h"
_Static_assert(offsetof(PharaohWalkerQueryRecord,reserved_140)==0x140,"walker field offsets");
_Static_assert(sizeof(PharaohDirectionPair32)==8,"coordinate table stride");
static void store32(uint8_t *p,uint32_t value){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(value>>(8*i));}
static void advance(const PharaohRandomGeneratorContext *c,int32_t action){
    PharaohRandomGeneratorValues *r=c->values;
    c->pool[*c->pool_index]=r->random_1_7_bit;
    int32_t next=(int32_t)((uint32_t)*c->pool_index+1);*c->pool_index=next;
    if(next>=100)*c->pool_index=0;
    uint32_t a=r->seed_1,b=r->seed_2;
    for(int i=0;i<31;++i){a=(a>>1)|(((a^(a>>4))&1u)<<30);b=(b>>1)|(((b^(b>>4))&1u)<<30);}
    r->seed_1=a;r->random_1_3_bit=a&7;r->seed_2=b;r->random_2_15_bit=b&0x7fff;
    if(action==19){r->random_2_3_bit=b&7;r->random_1_15_bit=a&0x7fff;r->random_1_7_bit=a&127;r->random_2_7_bit=b&127;}
    else{r->random_1_15_bit=a&0x7fff;r->random_2_7_bit=b&127;r->random_2_3_bit=b&7;r->random_1_7_bit=a&127;}
}
uint32_t pharaoh_walker_water_destination_live(const PharaohWaterDestinationLive *c,int32_t id,uint32_t action){
    PharaohWalkerQueryRecord *w=&c->walkers[id];w->action_state=(uint8_t)action;uint32_t result;
    if(action==18){advance(&c->random,18);uint32_t v=c->random.values->random_1_15_bit;result=v/100;
        w->wait_ticks=(int16_t)(v%100+250);store32(w->reserved_140+4,12);
    }else if(action==19){
        store32(w->reserved_140+4,12);advance(&c->random,19);unsigned dir=c->random.values->random_1_15_bit&7u,i;
        result=0;
        for(i=0;i<8;i++,dir=(dir+1)&7){int32_t off=(int32_t)((uint32_t)w->grid_offset+(uint32_t)c->directions[dir]);uint32_t flags=c->terrain[off];
            if((flags&4u)&&!(flags&0x80000u)){
                w->destination_x=(int16_t)((uint16_t)w->x+(uint16_t)c->coordinates[dir].x);
                w->destination_y=(int16_t)((uint16_t)w->y+(uint16_t)c->coordinates[dir].y);result=(uint16_t)w->destination_y;break;
            }}
        if(i==8){int32_t x=id,y=(int32_t)action;int32_t found=pharaoh_map_ring_actor_search(c->search,w->x,w->y,0,0,4,&x,&y,5,id);
            if(!found){w->destination_x=w->x;w->destination_y=w->y;result=(uint16_t)w->x;}
            else{w->destination_x=(int16_t)x;w->destination_y=(int16_t)y;result=((uint32_t)found&0xffff0000u)|(uint16_t)y;}}
    }else if(action==26){store32(w->reserved_140+4,12);w->wait_ticks=20;result=0;}
    else{result=c->other_destination(c->user,id);store32(w->reserved_140+4,7);w->wait_ticks=200;}
    store32(w->reserved_140+8,0);return result;
}
