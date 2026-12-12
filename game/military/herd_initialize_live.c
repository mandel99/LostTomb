#include "pharaoh/military/herd_initialize_live.h"
#include "pharaoh/walker/walker_action_ids.h"

static void push_random(const PharaohRandomGeneratorContext *r)
{
    const int32_t i=*r->pool_index;
    r->pool[i]=r->values->random_1_7_bit;
    *r->pool_index=i+1;
}
static void advance_seeds(const PharaohRandomGeneratorContext *r)
{
    if (*r->pool_index>=100) *r->pool_index=0;
    PharaohRandomGeneratorValues *v=r->values;
    uint32_t a=v->seed_1,b=v->seed_2;
    for (int i=0;i<31;++i) {
        a=(a>>1)|(((a^(a>>4))&1u)<<30);
        b=(b>>1)|(((b^(b>>4))&1u)<<30);
    }
    v->random_1_15_bit=a&0x7fff; v->random_1_7_bit=a&0x7f;
    v->random_1_3_bit=a&7; v->random_2_15_bit=b&0x7fff;
    v->random_2_7_bit=b&0x7f; v->random_2_3_bit=b&7;
    v->seed_1=a; v->seed_2=b;
}
static void advance_random(const PharaohRandomGeneratorContext *r)
{
    push_random(r); advance_seeds(r);
}
static int32_t point_x(const PharaohHerdInitializeLive *c,int mode,int i)
{ return mode ? c->wide_x[i] : c->short_x[i]; }
static int32_t point_y(const PharaohHerdInitializeLive *c,int mode,int i)
{ return mode ? c->wide_y[i] : c->short_y[i]; }
static void initialize_group(const PharaohHerdInitializeLive *c,int mode,int point,
    int32_t type,int32_t count,int32_t id)
{
    PharaohArmyFormation *f=&c->formations[id];
    f->destination_x=(int16_t)point_x(c,mode,point);
    f->destination_y=(int16_t)point_y(c,mode,point);
    f->herd_action=0;
    f->herd_kind=(uint8_t)(mode+1);
    f->wait_ticks=24;
    f->maximum_walkers=(uint8_t)count;
    const PharaohHerdSpawnOffset *offsets=mode?c->wide_offsets:c->short_offsets;
    for (int32_t ordinal=0;ordinal<count;++ordinal) {
        advance_random(c->random);
        int32_t n=ordinal;
        for (int attempt=0;attempt<16;++attempt) {
            int32_t x=point_x(c,mode,point)+offsets[n].x;
            int32_t y=point_y(c,mode,point)+offsets[n].y;
            int32_t tile=*c->grid_origin+x+228*y;
            if ((uint8_t)c->terrain_allowed(c->user_data,c->terrain[tile],(int8_t)mode)!=0) break;
            if (++n>=16) n=0;
        }
        /* Native creates a member even after all sixteen terrain tests fail. */
        advance_random(c->random);
        int32_t x=point_x(c,mode,point)+offsets[n].x;
        int32_t y=point_y(c,mode,point)+offsets[n].y;
        int32_t walker_id=c->create(c->user_data,1,type,x,y,
            (int8_t)(c->random->values->seed_1&7));
        PharaohWalkerQueryRecord *w=&c->walkers[walker_id];
        const int32_t pool_index=*c->random->pool_index;
        c->random->pool[pool_index]=c->random->values->random_1_7_bit;
        w->action_state=AnimalActionHidden;
        w->formation_id_60=(int16_t)id;
        if (!mode) w->wait_ticks=0;
        *c->random->pool_index=pool_index+1;
        advance_seeds(c->random);
        w->wait_ticks=(int16_t)((c->random->values->random_1_15_bit%25)*(mode?1u:4u));
        w->index_in_formation=(uint8_t)ordinal;
    }
}
/* 0x004BB3F0 */
void pharaoh_herds_initialize_live(const PharaohHerdInitializeLive *c)
{
    const int32_t difficulty=(uint8_t)*c->difficulty;
    const int32_t wide_type=c->wide_rules[difficulty].walker_type;
    const int32_t wide_count=c->wide_rules[difficulty].member_count;
    const int32_t idx=(int32_t)*c->variant+difficulty*2;
    const int32_t short_type=c->short_rules[idx].walker_type;
    const int32_t short_count=c->short_rules[idx].member_count;
    if (*c->suppress) return;
    for (int mode=0;mode<2;++mode) {
        int32_t type=mode?wide_type:short_type;
        int32_t count=mode?wide_count:short_count;
        for (int i=0;i<4;++i) {
            int32_t x=point_x(c,mode,i);
            if (x<=0) continue;
            int32_t y=point_y(c,mode,i);
            int32_t d=(uint8_t)*c->difficulty;
            int32_t allocation_mode=mode?c->wide_rules[d].allocation_mode:
                c->short_rules[(int32_t)*c->variant+d*2].allocation_mode;
            int32_t id=c->allocate(c->user_data,type,allocation_mode,0,x,y);
            if (id>0) initialize_group(c,mode,i,type,count,id);
        }
    }
}
