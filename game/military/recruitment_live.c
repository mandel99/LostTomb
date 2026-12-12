#include "pharaoh/military/recruitment_live.h"
#include "pharaoh/military/formation_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/core/integer_clamp.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohFormationCountRecord,fields.recruit_type)==0x46&&
    offsetof(PharaohFormationCountRecord,fields.strength)==0x7a&&
    offsetof(PharaohFormationCountRecord,fields.ship_walker_id)==0x84&&
    sizeof(PharaohFormationCountRecord)==0x90,"native formation fields");
_Static_assert(sizeof(PharaohFormationCountRecord)==0x90,"formation stride");
_Static_assert(offsetof(PharaohBuildingTypeRecord,secondary_input_stock)==0xcc,"secondary stock");
static int32_t diff(int32_t a,int32_t b) {return a>b?a-b:b-a;}
int32_t pharaoh_recruiter_create_soldier_live(const PharaohRecruitmentLiveContext *c,int32_t id) {
    PharaohBuildingTypeRecord *b=&c->buildings[id];
    int no_a=b->loads_stored_render<=0,no_b=b->secondary_input_stock<=0;
    int32_t best=0,best_type=0,best_distance=10000,academy=0;
    for(int32_t i=1;i<50;i++) {
        PharaohFormationCountRecord *f=&c->formations[i];
        if(f->fields.state!=FormationStateInUse || !f->fields.flag_42 || f->fields.deployment_status>=0) continue;
        int32_t t=f->fields.recruit_type;
        if(t<=0 || f->fields.ship_walker_id || (t==LegionRecruitCharioteers && no_b) || (t==LegionRecruitInfantry && no_a)) continue;
        const PharaohBuildingTypeRecord *fort=&c->buildings[f->fields.building_id];
        int32_t dx=diff(b->x,fort->x),dy=diff(b->y,fort->y),d=dx>dy?dx:dy;
        *c->distance_dx=dx;*c->distance_dy=dy;
        if(t>best_type || (t==best_type && d<best_distance)) {best=i;best_type=t;best_distance=d;}
    }
    if(best) {
        PharaohFormationCountRecord *f=&c->formations[best];
        int32_t wid=pharaoh_walker_create(c->create,b->player,f->fields.type,*c->result_x,*c->result_y,0);
        PharaohWalkerQueryRecord *w=&c->walkers[wid];
        int32_t t=f->fields.type;
        w->formation_id_60=(int16_t)best;w->reserved_062[1]=1;
        if(t==WalkerTypeCharioteer && b->secondary_input_stock>0) b->secondary_input_stock=(int16_t)(b->secondary_input_stock-100);
        else if(t==WalkerTypeInfantry && b->loads_stored_render>0) b->loads_stored_render=(int16_t)(b->loads_stored_render-100);
        academy=c->find_academy(c->user_data,best);
        if(!academy) w->action_state=SoldierActionJoiningLegion;
        else {
            const PharaohBuildingTypeRecord *a=&c->buildings[academy];
            if(!pharaoh_map_has_road_access(c->road,a->x,a->y,a->size)) w->action_state=SoldierActionReturningToRest;
            else {
                /* Native global result aliases road context result; bind/sync at integration. */
                w->terrain_usage=10;w->action_state=SoldierActionGoingToAcademy;
                w->destination_x=(int16_t)*c->result_x;w->destination_y=(int16_t)*c->result_y;
                w->destination_grid_offset=(int32_t)((uint32_t)*c->grid_origin+(uint32_t)w->destination_x+(uint32_t)w->destination_y*228u);
            }
        }
    }
    pharaoh_formation_calculate_figures(c->counts);
    int32_t bonus=c->training_bonus_eax(c->user_data,academy);
    if(!best) return 0;
    PharaohFormationCountRecord *f=&c->formations[best];
    int32_t morale=f->fields.strength,n=f->fields.member_count;
    if(morale<25 && bonus==25) f->fields.strength=(int16_t)pharaoh_int32_divide_round_up((n-1)*morale+25,n);
    else {
        int32_t numer=(int32_t)((uint32_t)((2*n-1)*morale)+(uint32_t)bonus),denom=2*n;
        if(pharaoh_int32_divide_round_up(numer,denom)<100) f->fields.strength=(int16_t)pharaoh_int32_divide_round_up(numer,denom);
        else f->fields.strength=100;
    }
    return 1;
}
