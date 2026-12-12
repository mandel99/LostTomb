#include "pharaoh/city/health_rating_live.h"
#include "pharaoh/core/percentage_scale.h"
#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/core/x87_numeric.h"
#include "pharaoh/building/building_state_ids.h"
static int32_t add32(int32_t a,int32_t b) {return (int32_t)((uint32_t)a+(uint32_t)b);}
static PharaohHealthPlayerLive *player(PharaohHealthRatingLive *c) {return &c->players[*c->current_player];}
void pharaoh_city_health_update_rating_live(PharaohHealthRatingLive *c) {
    PharaohHealthPlayerLive *p=player(c);
    p->plague_house_count=0;
    int shortcut=*c->robber_warning<2 && *c->scenario_penalty==0;
    if(shortcut) {p->health=75;p->target_health=75;}
    else {
        int32_t total=0,weighted=0;
        for(int32_t id=1;id<4000;++id) {
            PharaohBuildingTypeRecord *b=&c->buildings[id];
            if(b->state!=BuildingStateInUse || !b->house_size || !b->house_population) continue;
            total=add32(total,b->house_population);
            pharaoh_house_update_health(c->house,id,*c->recalculate);
            if(b->house_malaria_risk==1000) {
                pharaoh_city_health_spread_plague(c->disease,id);
                p=player(c);p->plague_house_count=add32(p->plague_house_count,1);
            } else if(b->house_plague_risk==1000) HouseSpreadMalaria(c->disease,id);
            int32_t score=(b->house_mortuary_access?25:0)+(b->house_physician_access?15:0)+(b->house_food_variety?10:0)+(b->house_food_variety>1?5:0)+(b->house_food_variety>2?5:0)+(b->house_food_variety&&b->house_physician_access?40:0);
            /* 0056F7D4 holds binary32 0x3c23d70a; exact promotion to double. */
            const double factor=(double)0.01f;
            const double population=b->house_population;
            weighted=add32(weighted,pharaoh_x87_i32_multiply_pair(score,&factor,&population));
        }
        *c->recalculate=0;
        PharaohPercentageScaleResult percent=pharaoh_scale_value_to_percent(weighted,total);
        if(percent.status!=PHARAOH_PERCENTAGE_SCALE_VALUE) {c->divide_fault(c->user);return;}
        p=player(c);p->target_health=percent.value;
        int32_t bonus=0;
        for(int i=0;i<10;++i) if(p->population<c->population_bonus[i][0]) {bonus=c->population_bonus[i][1];break;}
        p->target_health=add32(percent.value,bonus);
        if(p->temple_enabled && pharaoh_building_group_index(c->buildings,p->temple_id)==4 && pharaoh_temple_upgrade_present(c->buildings,player(c)->temple_id,1)) {
            int32_t value=pharaoh_adjust_by_percentage(player(c)->target_health,105);
            player(c)->target_health=value;
        }
        if((uint8_t)pharaoh_random_generator_roll_disease(c->random,player(c)->health)) pharaoh_city_start_plague(c->gods,0);
        p=player(c);
        int32_t old=p->health,message=0;
        if(old<p->target_health) {
            p->health=add32(old,2);
            if(p->health>p->target_health) p->health=p->target_health;
            int32_t n=p->health;
            if(old/10!=n/10 && p->population>300 && n>=10 && n<40) message=98+n/10;
        } else if(old>p->target_health) {
            p->health=add32(old,-2);
            if(p->health<p->target_health) p->health=p->target_health;
            int32_t n=p->health;
            if(((old/10!=n/10 && p->population>300)||n<20)&&n<40) message=95+(n<10?0:n/10);
        }
        if(message) {c->post_message(c->user,message,0,0);p=player(c);}
        if(p->health>100) p->health=100;
        if(p->health<0) p->health=0;
    }
    for(int32_t id=1;id<4000;++id) {
        PharaohBuildingTypeRecord *b=&c->buildings[id];
        if(b->state==BuildingStateInUse && b->house_size && b->render_warning_087 && b->native_f0) {
            b->native_f0=add32(b->native_f0,-1);
            if(!b->native_f0) b->render_warning_087=0;
        }
    }
    if(!shortcut) {pharaoh_city_health_decrease_plague_distance(c->disease);pharaoh_city_health_post_disease_messages(c->disease);}
}
