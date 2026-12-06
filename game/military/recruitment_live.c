#include "pharaoh/military/recruitment_live.h"
#include "pharaoh/core/integer_clamp.h"
#include <stddef.h>
_Static_assert(sizeof(PharaohFormationCountRecord)==0x90,"formation stride");
_Static_assert(offsetof(PharaohBuildingTypeRecord,secondary_input_stock)==0xcc,"secondary stock");
static int16_t get16(const PharaohFormationCountRecord *f,unsigned off) {const uint8_t *p=(const uint8_t *)f+off;return (int16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));}
static uint32_t get32(const PharaohFormationCountRecord *f,unsigned off) {const uint8_t *p=(const uint8_t *)f+off;return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void put16(PharaohFormationCountRecord *f,unsigned off,int32_t v) {uint8_t *p=(uint8_t *)f+off;p[0]=(uint8_t)v;p[1]=(uint8_t)((uint32_t)v>>8);}
static int32_t diff(int32_t a,int32_t b) {return a>b?a-b:b-a;}
int32_t pharaoh_recruiter_create_soldier_live(const PharaohRecruitmentLiveContext *c,int32_t id) {
    PharaohBuildingTypeRecord *b=&c->buildings[id];
    int no_a=b->loads_stored<=0,no_b=b->secondary_input_stock<=0;
    int32_t best=0,best_type=0,best_distance=10000,academy=0;
    for(int32_t i=1;i<50;i++) {
        PharaohFormationCountRecord *f=&c->formations[i];
        if(f->fields.state!=1 || !f->fields.flag_42 || get16(f,0x82)>=0) continue;
        int32_t t=get16(f,0x46);
        if(t<=0 || get32(f,0x84) || (t==3 && no_b) || (t==2 && no_a)) continue;
        const PharaohBuildingTypeRecord *fort=&c->buildings[get16(f,6)];
        int32_t dx=diff(b->x,fort->x),dy=diff(b->y,fort->y),d=dx>dy?dx:dy;
        *c->distance_dx=dx;*c->distance_dy=dy;
        if(t>best_type || (t==best_type && d<best_distance)) {best=i;best_type=t;best_distance=d;}
    }
    if(best) {
        PharaohFormationCountRecord *f=&c->formations[best];
        int32_t wid=pharaoh_walker_create(c->create,b->player,get16(f,4),*c->result_x,*c->result_y,0);
        PharaohWalkerQueryRecord *w=&c->walkers[wid];
        int32_t t=get16(f,4);
        w->formation_id_60=(int16_t)best;w->reserved_062[1]=1;
        if(t==13 && b->secondary_input_stock>0) b->secondary_input_stock=(int16_t)(b->secondary_input_stock-100);
        else if(t==12 && b->loads_stored>0) b->loads_stored=(int16_t)(b->loads_stored-100);
        academy=c->find_academy(c->user_data,best);
        if(!academy) w->action_state=22;
        else {
            const PharaohBuildingTypeRecord *a=&c->buildings[academy];
            if(!pharaoh_map_has_road_access(c->road,a->x,a->y,a->size)) w->action_state=9;
            else {
                /* Native global result aliases road context result; bind/sync at integration. */
                w->terrain_usage=10;w->action_state=13;
                w->destination_x=(int16_t)*c->result_x;w->destination_y=(int16_t)*c->result_y;
                w->destination_grid_offset=(int32_t)((uint32_t)*c->grid_origin+(uint32_t)w->destination_x+(uint32_t)w->destination_y*228u);
            }
        }
    }
    pharaoh_formation_calculate_figures(c->counts);
    int32_t bonus=c->training_bonus_eax(c->user_data,academy);
    if(!best) return 0;
    PharaohFormationCountRecord *f=&c->formations[best];
    int32_t morale=get16(f,0x7a),n=f->fields.member_count;
    if(morale<25 && bonus==25) put16(f,0x7a,pharaoh_int32_divide_round_up((n-1)*morale+25,n));
    else {
        int32_t numer=(int32_t)((uint32_t)((2*n-1)*morale)+(uint32_t)bonus),denom=2*n;
        if(pharaoh_int32_divide_round_up(numer,denom)<100) put16(f,0x7a,pharaoh_int32_divide_round_up(numer,denom));
        else put16(f,0x7a,100);
    }
    return 1;
}
