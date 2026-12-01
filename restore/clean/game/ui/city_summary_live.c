#include "pharaoh/ui/city_summary_live.h"
#include <stddef.h>
#include <limits.h>
_Static_assert(offsetof(PharaohScenarioEvent,item_runtime_value)==4 && offsetof(PharaohScenarioEvent,state)==0x30,"native event fields");
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t mul(int32_t a,int32_t b){return (int32_t)((uint32_t)a*(uint32_t)b);}
static const uint8_t *player(const PharaohCitySummaryLive *c){return c->players+(size_t)*c->current_player*0x49d8u;}
static int32_t field(const PharaohCitySummaryLive *c,unsigned off){const uint8_t*p=player(c)+off;return (int32_t)((uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24));}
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
    heading(c,1);a=field(c,0x10);
    if(a<=0){msg(c,1,0x14,font(c,BAD));b=field(c,0x4540);if(b)label(c,1,0x3d,add(b,0x20),font(c,BAD),dx(c));}
    else if(a>=100)msg(c,1,0x1f,font(c,GOOD));
    else {f=font(c,a<30?BAD:a<50?NORMAL:GOOD);msg(c,1,a/10+0x15,f);if(field(c,0x10)<50&&(b=field(c,0x4540))!=0)label(c,1,0x3d,add(b,0x1f),f,dx(c));}
    heading(c,2);a=field(c,0x2740);f=font(c,GOOD);
    if(a==0){if(add(field(c,0x4644),field(c,0x4634))>3){e=0x2b;f=font(c,BAD);}
        else if(field(c,0x273c)>=5)e=0x2c;
        else if(field(c,0x2728)==0&&field(c,0x38)>0){if(field(c,0x272c)>=80)e=0x2c;else{e=add(field(c,0x4410),0x2e);f=font(c,BAD);}}
        else{e=0x2d;f=font(c,BAD);}}
    else if(a==1){e=field(c,0x2728)==0&&field(c,0x38)>0?add(field(c,0x4410),0x35):0x34;f=font(c,BAD);}
    else e=0x3b;
    msg(c,2,e,f);
    heading(c,3);a=field(c,0x2bfc);b=field(c,0x2c04);f=font(c,GOOD);
    if(a<=5&&b<=5)msg(c,3,0x54,f);
    else {if(a>17){e=0x4c;f=font(c,BAD);}else if(a>10){e=0x4d;f=font(c,NORMAL);}else if(a>5)e=0x4e;else if(a>0)e=0x4f;else if(b>20){e=0x50;f=font(c,BAD);}else if(b>10){e=0x51;f=font(c,NORMAL);}else e=0x52;
        msg(c,3,e,f);if(a>0)num(c,3,field(c,0x2bfc),c->percent_suffix,f);else if((b=field(c,0x2c04))>0){num(c,3,b,c->number_suffix,f);label(c,3,8,0xd,f,dx(c));}}
    heading(c,4);
    if(*c->scenario_flag)msg(c,4,0x5e,font(c,GOOD));
    else if((a=field(c,0x2b18))<=0)msg(c,4,0x5f,font(c,BAD));
    else {if(!divide(c,mul(field(c,0x296c),100),field(c,0x45ac),&v))return;
        if(v<50)msg(c,4,0x60,font(c,NORMAL));else{msg(c,4,0x62,font(c,GOOD));num(c,4,field(c,0x2b18),c->number_suffix,font(c,GOOD));label(c,4,8,5,font(c,GOOD),dx(c));}}
    f=font(c,GOOD);heading(c,5);e=0x12;
    if(field(c,0x24)!=0){PharaohFoodSupplyQueryResult r=pharaoh_city_food_supply_query(c->food);if(r.status!=PHARAOH_PERCENTAGE_SCALE_VALUE){c->divide_fault(u);return;}
        if(!divide(c,mul(r.value,100),field(c,0x24),&v))return;
        if(v>150)e=13;else if(v>110)e=14;else if(v>95)e=15;else if(v>85)e=16;else if(v>70){e=17;f=font(c,NORMAL);}else f=font(c,BAD);
    }else f=font(c,BAD);
    label(c,5,0x3d,e,f,dx(c));
    heading(c,6);a=field(c,0x18);msg(c,6,add(a/10,0x67),font(c,a<20?BAD:a<30?NORMAL:GOOD));
    heading(c,7);int low=0,high=0,minimum=100;const uint8_t*p=player(c)+0x4390;
    for(int i=0;i<5;i++){int v0=p[i]<128?p[i]:(int)p[i]-256;if(v0<30)low++;if(v0<minimum)minimum=v0;}
    for(int i=0;i<5;i++){int v0=p[i]<128?p[i]:(int)p[i]-256;if(v0>70)high++;}
    f=font(c,GOOD);if(low){e=0x7d+2*(4-(low>4?4:low));if(minimum<20){e++;f=font(c,NORMAL);}}else e=0x85+(high>4?4:high);
    msg(c,7,e,f);
    heading(c,8);v=-1;f=font(c,GOOD);a=add(field(c,0x2c48),field(c,0x2c44));
    b=1;if(a!=0&&!divide(c,add(field(c,0x2c40),field(c,0x2c3c)),a,&b))return;
    if(b<1){e=0x97;f=font(c,NORMAL);}else{a=field(c,0xc);b=field(c,0x2cbc);if(a>b){e=0x98;v=sub(a,b);}else if(a<b){e=0x9a;v=sub(b,a);f=font(c,NORMAL);}else e=0x99;}
    msg(c,8,e,f);if(v!=-1)num(c,8,v,c->money_suffix,f);
    heading(c,9);v=-1;a=field(c,0x4760);f=font(c,GOOD);
    if(a>=10){e=0x9f;f=font(c,BAD);v=field(c,0x4764);}else if(a==0)e=0xa3;else{v=field(c,0x4764);if(a<2)e=0xa2;else if(a<5)e=0xa1;else{e=0xa0;f=font(c,NORMAL);}}
    msg(c,9,e,f);if(v!=-1){num(c,9,v,c->number_suffix,f);label(c,9,0x3d,0xa4,f,dx(c));}
    int active=0,waiting=0,arrived=0;
    for(PharaohScenarioEvent*t=pharaoh_scenario_request_next_active(c->events,*c->event_count,0);t;t=pharaoh_scenario_request_next_active(c->events,*c->event_count,t)){
        if(t->item_runtime_value==0x25){if(pharaoh_event_record_is_enabled_0044d4c0((const uint8_t*)t))active=1;if(t->state==5)waiting=1;if(t->state==6||t->state==7)arrived=1;}}
    heading(c,10);f=font(c,GOOD);
    if(field(c,0x4644)){e=0xae;f=font(c,BAD);}else if(field(c,0x4634)){e=0xad;f=font(c,BAD);}else if(pharaoh_message_invasion_running(c->messages)){e=0xac;f=font(c,BAD);}else if(arrived||waiting)e=0xb0;else if(active)e=0xaf;else e=field(c,0x4678)>=0?0xab:0xaa;
    label(c,10,0x3d,e,f,dx(c));
    a=0;
    for(PharaohScenarioEvent*t=pharaoh_scenario_request_next_active(c->events,*c->event_count,0);t;t=pharaoh_scenario_request_next_active(c->events,*c->event_count,t)){
        if(pharaoh_event_record_is_enabled_0044d4c0((const uint8_t*)t)){if(a>=5)break;if(t->item_runtime_value!=0)a++;}}
    f=font(c,GOOD);heading(c,11);msg(c,11,a==0?0xbb:a<=2?0xba:a<=4?0xb9:0xb8,f);
    heading(c,12);v=add(pharaoh_floodplain_current_quality(c->flood,c->buildings,*c->osiris_complex_id,*c->osiris_complex_count),19)/20;
    msg(c,12,add(v,0xc0),font(c,v==0?BAD:v==1?NORMAL:GOOD));
    if(v!=0)msg(c,13,add(add((*c->flood_month%30)/15,0xc2),mul(*c->flood_phase,2)),font(c,GOOD));
}
