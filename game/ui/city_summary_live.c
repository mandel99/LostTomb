#include "pharaoh/ui/city_summary_live.h"
#include "pharaoh/events/event_queries.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/ui/window_ids.h"
#include "pharaoh/ui/military_advisor.h"
#include <stddef.h>
#include <limits.h>
#include <string.h>
#include "pharaoh/events/event_actions.h"
_Static_assert(offsetof(PharaohScenarioEvent,item_runtime_value)==4 && offsetof(PharaohScenarioEvent,state)==0x30,"native event fields");
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t mul(int32_t a,int32_t b){return (int32_t)((uint32_t)a*(uint32_t)b);}
static const PharaohScenarioPlayerRuntime *player(const PharaohCitySummaryLive *c)
{return (const PharaohScenarioPlayerRuntime *)(const void *)c->players+(size_t)*c->current_player;}
static int32_t font(const PharaohCitySummaryLive*c,int i){return c->g->fonts[i];}
#define GOOD PHARAOH_FONT_F94
#define NORMAL PHARAOH_FONT_HEADING
#define BAD PHARAOH_FONT_HIGHLIGHT
static int32_t dx(const PharaohCitySummaryLive*c){return add(*c->g->text_width,140);}
static void label(const PharaohCitySummaryLive*c,int row,int group,int entry,int f,int x){
    c->draw->text_rect(c->draw->user_data,group,entry,c->rows[row-1].rect,f,0,x,0,*c->g->origin_x,*c->g->origin_y);
}
static void heading(const PharaohCitySummaryLive*c,int row){label(c,row,0x3d,row,font(c,NORMAL),0);*c->g->text_width=0;}
static void msg(const PharaohCitySummaryLive*c,int row,int entry,int f){label(c,row,0x3d,entry,f,140);}
static void num(const PharaohCitySummaryLive*c,int row,int32_t value,const char*s,int f){c->number_rect(c->draw->user_data,value,0x40,s,c->rows[row-1].rect,f,0,dx(c),0);}
static int divide(const PharaohCitySummaryLive*c,int32_t a,int32_t b,int32_t*out){
    if(b==0||(a==INT32_MIN&&b==-1)){c->divide_fault(c->draw->user_data);return 0;}*out=a/b;return 1;
}
void pharaoh_city_summary_draw_live(const PharaohCitySummaryLive*c){
    const PharaohWindowGlobals*g=c->g;const PharaohWindowDrawOperations*o=c->draw;void*u=o->user_data;
    int32_t x=*g->origin_x,y=*g->origin_y,gap=sub(5,*g->open_ticks);
    *g->panel_x=x;*g->panel_y=y;*g->panel_width=40;*g->panel_height=24;
    if(gap>=5)return;
    if(gap>0){o->rect(u,add(x,gap*16),add(y,gap*8),(40-gap*2)*16,(24-gap*2)*16,0);return;}
    o->panel(u,x,y,40,24);
    o->sprite(u,add(*c->portrait_image,11),add(*g->panel_x,10),add(*g->panel_y,10));
    o->text(u,0x3d,0,add(*g->panel_x,60),add(*g->panel_y,12),font(c,PHARAOH_FONT_TITLE),0,*g->origin_x,*g->origin_y);
    o->text(u,0x3d,0xda,add(*g->panel_x,60),add(*g->panel_y,350),font(c,PHARAOH_FONT_NORMAL),0,*g->origin_x,*g->origin_y);
    o->inner_panel(u,add(*g->panel_x,32),add(*g->panel_y,60),36,17,*g->origin_x,*g->origin_y);
    for(int i=0;i<12;i++)o->sprite(u,*c->row_image,add(*g->panel_x,40),add(*g->panel_y,67+20*i));
    int32_t a,b,v,e,f;
    heading(c,1);a=player(c)->happiness;
    if(a<=0){msg(c,1,0x14,font(c,BAD));b=player(c)->sentiment_low_mood_cause;if(b)label(c,1,0x3d,add(b,0x20),font(c,BAD),dx(c));}
    else if(a>=100)msg(c,1,0x1f,font(c,GOOD));
    else {f=font(c,a<30?BAD:a<50?NORMAL:GOOD);msg(c,1,a/10+0x15,f);if(player(c)->happiness<50&&(b=player(c)->sentiment_low_mood_cause)!=0)label(c,1,0x3d,add(b,0x1f),f,dx(c));}
    heading(c,2);a=player(c)->migration_state;f=font(c,GOOD);
    if(a==0){if(add(player(c)->kingdom_soldiers_present,player(c)->enemy_presence_ticks)>3){e=0x2b;f=font(c,BAD);}
        else if(player(c)->migration_newcomers>=5)e=0x2c;
        else if(player(c)->refused_immigrants_today==0&&player(c)->room_in_houses>0){if(player(c)->migration_percentage>=80)e=0x2c;else{e=add(player(c)->no_immigration_cause,0x2e);f=font(c,BAD);}}
        else{e=0x2d;f=font(c,BAD);}}
    else if(a==1){e=player(c)->refused_immigrants_today==0&&player(c)->room_in_houses>0?add(player(c)->no_immigration_cause,0x35):0x34;f=font(c,BAD);}
    else e=0x3b;
    msg(c,2,e,f);
    heading(c,3);a=player(c)->unemployment_rate;b=player(c)->labor_unfilled;f=font(c,GOOD);
    if(a<=5&&b<=5)msg(c,3,0x54,f);
    else {if(a>17){e=0x4c;f=font(c,BAD);}else if(a>10){e=0x4d;f=font(c,NORMAL);}else if(a>5)e=0x4e;else if(a>0)e=0x4f;else if(b>20){e=0x50;f=font(c,BAD);}else if(b>10){e=0x51;f=font(c,NORMAL);}else e=0x52;
        msg(c,3,e,f);if(a>0)num(c,3,player(c)->unemployment_rate,c->percent_suffix,f);else if((b=player(c)->labor_unfilled)>0){num(c,3,b,c->number_suffix,f);label(c,3,8,0xd,f,dx(c));}}
    heading(c,4);
    if(*c->scenario_flag)msg(c,4,0x5e,font(c,GOOD));
    else if((a=(int32_t)player(c)->food_months)<=0)msg(c,4,0x5f,font(c,BAD));
    else {if(!divide(c,mul((int32_t)player(c)->food_stored_total,100),player(c)->food_monthly_need,&v))return;
        if(v<50)msg(c,4,0x60,font(c,NORMAL));else{msg(c,4,0x62,font(c,GOOD));num(c,4,(int32_t)player(c)->food_months,c->number_suffix,font(c,GOOD));label(c,4,8,5,font(c,GOOD),dx(c));}}
    f=font(c,GOOD);heading(c,5);e=0x12;
    if(player(c)->population!=0){PharaohFoodSupplyQueryResult r=pharaoh_city_food_supply_query(c->food);if(r.status!=PHARAOH_PERCENTAGE_SCALE_VALUE){c->divide_fault(u);return;}
        if(!divide(c,mul(r.value,100),player(c)->population,&v))return;
        if(v>150)e=13;else if(v>110)e=14;else if(v>95)e=15;else if(v>85)e=16;else if(v>70){e=17;f=font(c,NORMAL);}else f=font(c,BAD);
    }else f=font(c,BAD);
    label(c,5,0x3d,e,f,dx(c));
    heading(c,6);a=player(c)->health_rating;msg(c,6,add(a/10,0x67),font(c,a<20?BAD:a<30?NORMAL:GOOD));
    heading(c,7);int low=0,high=0,minimum=100;const int8_t*p=player(c)->god_moods;
    for(int i=0;i<5;i++){int v0=p[i];if(v0<30)low++;if(v0<minimum)minimum=v0;}
    for(int i=0;i<5;i++){int v0=p[i];if(v0>70)high++;}
    f=font(c,GOOD);if(low){e=0x7d+2*(4-(low>4?4:low));if(minimum<20){e++;f=font(c,NORMAL);}}else e=0x85+(high>4?4:high);
    msg(c,7,e,f);
    heading(c,8);v=-1;f=font(c,GOOD);a=add((int32_t)player(c)->taxes_uncollected[1],(int32_t)player(c)->taxes_uncollected[0]);
    b=1;if(a!=0&&!divide(c,add((int32_t)player(c)->taxes_collected[1],(int32_t)player(c)->taxes_collected[0]),a,&b))return;
    if(b<1){e=0x97;f=font(c,NORMAL);}else{a=player(c)->treasury;b=player(c)->treasury_copy;if(a>b){e=0x98;v=sub(a,b);}else if(a<b){e=0x9a;v=sub(b,a);f=font(c,NORMAL);}else e=0x99;}
    msg(c,8,e,f);if(v!=-1)num(c,8,v,c->money_suffix,f);
    heading(c,9);v=-1;a=player(c)->crime_level;f=font(c,GOOD);
    if(a>=10){e=0x9f;f=font(c,BAD);v=player(c)->criminals;}else if(a==0)e=0xa3;else{v=player(c)->criminals;if(a<2)e=0xa2;else if(a<5)e=0xa1;else{e=0xa0;f=font(c,NORMAL);}}
    msg(c,9,e,f);if(v!=-1){num(c,9,v,c->number_suffix,f);label(c,9,0x3d,0xa4,f,dx(c));}
    int active=0,waiting=0,arrived=0;
    for(PharaohScenarioEvent*t=pharaoh_scenario_request_next_active(c->events,*c->event_count,0);t;t=pharaoh_scenario_request_next_active(c->events,*c->event_count,t)){
        if(t->item_runtime_value==0x25){if(pharaoh_event_record_is_enabled_0044d4c0((const uint8_t*)t))active=1;if(t->state==PHARAOH_REQUEST_RECEIVED)waiting=1;if(t->state==PHARAOH_REQUEST_TROOPS_RETURN||t->state==PHARAOH_REQUEST_TROOPS_RETURN_TOO_LATE)arrived=1;}}
    heading(c,10);f=font(c,GOOD);
    if(player(c)->kingdom_soldiers_present){e=0xae;f=font(c,BAD);}else if(player(c)->enemy_presence_ticks){e=0xad;f=font(c,BAD);}else if(pharaoh_message_invasion_running(c->messages)){e=0xac;f=font(c,BAD);}else if(arrived||waiting)e=0xb0;else if(active)e=0xaf;else e=player(c)->soldiers>=0?0xab:0xaa;
    label(c,10,0x3d,e,f,dx(c));
    a=0;
    for(PharaohScenarioEvent*t=pharaoh_scenario_request_next_active(c->events,*c->event_count,0);t;t=pharaoh_scenario_request_next_active(c->events,*c->event_count,t)){
        if(pharaoh_event_record_is_enabled_0044d4c0((const uint8_t*)t)){if(a>=5)break;if(t->item_runtime_value!=0)a++;}}
    f=font(c,GOOD);heading(c,11);msg(c,11,a==0?0xbb:a<=2?0xba:a<=4?0xb9:0xb8,f);
    heading(c,12);v=add(FloodManagerGetFloodQuality(c->flood,c->buildings,*c->osiris_complex_id,*c->osiris_complex_count),19)/20;
    msg(c,12,add(v,0xc0),font(c,v==0?BAD:v==1?NORMAL:GOOD));
    if(v!=0)msg(c,13,add(add((*c->flood_month%30)/15,0xc2),mul(*c->flood_phase,2)),font(c,GOOD));
}

int32_t pharaoh_city_summary_advice_live(const PharaohCitySummaryLive *c,
    const PharaohRequestListOperations *requests,int32_t row,int32_t *advisor_cell,
    const uint8_t *menu_flags,PharaohImageButtonRecord *const *advisor_buttons)
{
    const PharaohWindowGlobals *g=c->g;const PharaohWindowDrawOperations *o=c->draw;void *u=o->user_data;
    int32_t e=-1,adv=0,v=0,w;
    switch(row){
    case 0:
        switch(player(c)->sentiment_low_mood_cause){case 1:case 5:adv=7;break;case 2:case 4:adv=1;break;case 3:adv=0xc;break;default:break;}
        if(player(c)->happiness<0x32) e=add(player(c)->sentiment_low_mood_cause,0x25);
        else if(player(c)->happiness<100){e=0x2a;adv=0;}
        break;
    case 1:
        e=player(c)->no_immigration_cause;
        if(e==0||e==1) adv=1; else if(e==2||e==3) adv=7;
        if(player(c)->migration_state==1){
            if(add(player(c)->kingdom_soldiers_present,player(c)->enemy_presence_ticks)<4){
                if(player(c)->migration_newcomers<5){
                    if(player(c)->refused_immigrants_today==0&&player(c)->room_in_houses>0){
                        if(player(c)->migration_percentage<0x50) e=add(e,0x3d); else {e=0x44;adv=0;}
                    }else{e=0x3c;adv=7;}
                }else{e=0x44;adv=0;}
            }else e=-1;
        }else if(player(c)->migration_state==0){
            if(player(c)->refused_immigrants_today==0&&player(c)->room_in_houses>0) e=add(e,0x46); else {adv=7;e=0x45;}
        }else{e=0x43;adv=0;}
        break;
    case 2:
        adv=1;v=player(c)->unemployment_rate;w=player(c)->labor_unfilled;
        if(v>=0x12) e=0x55; else if(v>=0xb) e=0x56; else if(v>=6) e=0x57; else if(v>=1) e=0x58;
        else if(w>=0x15) e=0x59; else if(w>=0xb) e=0x5a; else if(w>=6) e=0x5b; else if(w>0) e=0x5c;
        if(v<6&&w<6) e=0x5d;
        break;
    case 3:
        adv=7;
        if((int32_t)player(c)->food_months<1) e=99;
        else{
            if(!divide(c,mul((int32_t)player(c)->food_stored_total,100),player(c)->food_monthly_need,&v)) return 0;
            e=v<0x32?100:0x65+((int32_t)player(c)->food_months>0);
        }
        break;
    case 4:
        adv=7;
        if(player(c)->population==0) e=0xd4;
        else{
            const PharaohFoodSupplyQueryResult r=pharaoh_city_food_supply_query(c->food);
            if(r.status!=PHARAOH_PERCENTAGE_SCALE_VALUE){c->divide_fault(u);return 0;}
            if(!divide(c,mul(r.value,100),player(c)->population,&v)) return 0;
            e=v>0x96?0xd9:v>0x6e?0xd8:v>0x5f?0xd7:v>0x55?0xd6:v>=0x47?0xd5:0xd4;
        }
        break;
    case 5:
        adv=8;
        if(!divide(c,player(c)->health_rating,10,&v)) return 0;
        e=add(v,0x72);
        break;
    case 6:{
        int32_t low=0,high=0;int8_t least=100;
        adv=0xb;
        for(unsigned i=0;i<5;++i){
            const int8_t m=player(c)->god_moods[i];
            if(m<40) ++low;
            if(m<least) least=m;
        }
        for(unsigned i=0;i<5;++i) if(player(c)->god_moods[i]>60) ++high;
        if(low==0){if(high==0) e=0x92; else if(high==1) e=0x93; else if(high==2) e=0x94;}
        else if(low<4){
            if(low==3) e=0x8c+(least<20); else if(low==2) e=0x8e+(least<20); else if(low==1) e=0x90+(least<20);
        }else e=0x8a+(least<20);
        break;}
    case 7:{
        const int32_t d=add((int32_t)player(c)->taxes_uncollected[1],(int32_t)player(c)->taxes_uncollected[0]);
        adv=0xc;
        if(d!=0&&!divide(c,add((int32_t)player(c)->taxes_collected[1],(int32_t)player(c)->taxes_collected[0]),d,&v)) return 0;
        if(d==0||v>0){
            if(player(c)->treasury_copy<player(c)->treasury) e=0x9c;
            else e=0x9d+(player(c)->treasury<player(c)->treasury_copy);
        }else e=0x9b;
        break;}
    case 8:
        adv=0xc;v=player(c)->crime_level;
        if(v>=10) e=0xa5; else if(v==0) e=0xa9; else if(v<2) e=0xa8; else e=0xa6+(v<5);
        break;
    case 9:{
        uint8_t war=0,threat=0,enabled=0;
        for(const uint8_t *q=requests->next(requests->user_data,NULL);q!=NULL;
            q=requests->next(requests->user_data,q)){
            const PharaohScenarioEvent *const request=(const PharaohScenarioEvent *)(const void *)q;
            const int16_t type=request->item_runtime_value;
            int16_t state;
            if(type!=0x25) continue;
            if(requests->is_enabled(requests->user_data,q)) enabled=1;
            state=request->state;
            if(state==5) threat=1;
            if(state==6||state==7) war=1;
        }
        adv=2;
        if(player(c)->kingdom_soldiers_present!=0) e=0xb5;
        else if(player(c)->enemy_presence_ticks!=0) e=0xb4;
        else if(pharaoh_message_invasion_running(c->messages)!=0) e=0xb3;
        else if(war||threat) e=0xb7;
        else if(enabled) e=0xb6;
        else e=0xb1+(player(c)->soldiers>=0);
        break;}
    case 10:{
        int32_t n=0;
        for(const uint8_t *q=requests->next(requests->user_data,NULL);q!=NULL;
            q=requests->next(requests->user_data,q)){
            if(!requests->is_enabled(requests->user_data,q)) continue;
            if(n>=5) break;
            const int16_t type=((const PharaohScenarioEvent *)(const void *)q)->item_runtime_value;
            if(type!=0) ++n;
        }
        adv=4;
        e=n==0?0xbf:n<=2?0xbe:0xbc+(n<=4);
        break;}
    case 11:
        adv=7;
        e=add(add(FloodManagerGetFloodQuality(c->flood,c->buildings,
            *c->osiris_complex_id,*c->osiris_complex_count),0x13)/0x14,0xc6);
        break;
    default:break;
    }
    *advisor_cell=adv;
    if(e<0) return 1;
    o->grey_rect(u,add(*g->panel_x,0x20),add(*g->panel_y,0x3c),0x240,0x110,0);
    o->panel(u,add(*g->panel_x,0x10),add(*g->panel_y,0x90),0x26,0xb);
    c->multiline(u,0x3d,e,add(*g->panel_x,0x20),add(*g->panel_y,0xa0),0x264,g->fonts[0],0,*g->origin_x,*g->origin_y);
    o->centered(u,0xd,1,add(*g->panel_x,0x10),add(*g->panel_y,0x128),0x260,g->fonts[0],0,*g->origin_x,*g->origin_y);
    if(menu_flags[adv]!=0)
        o->image_buttons(u,add(*g->panel_x,0x20),add(*g->panel_y,0x110),advisor_buttons[adv],1);
    return 1;
}
