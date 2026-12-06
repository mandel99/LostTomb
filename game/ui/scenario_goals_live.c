#include "pharaoh/ui/scenario_goals_live.h"
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static void label(const PharaohScenarioGoalsLive*c,int32_t e,int32_t x,int32_t y,int32_t font){const PharaohWindowDrawOperations*d=c->draw;d->text(d->user_data,44,e,x,y,font,0,*c->origin_x,*c->origin_y);}
static void center(const PharaohScenarioGoalsLive*c,int32_t g,int32_t e,int32_t x,int32_t y,int32_t w){const PharaohWindowDrawOperations*d=c->draw;d->centered(d->user_data,g,e,x,y,w,*c->normal_font,0,*c->origin_x,*c->origin_y);}
static void border(const PharaohScenarioGoalsLive*c,int32_t x,int32_t y,int32_t w,int32_t focus){const PharaohWindowDrawOperations*d=c->draw;d->border(d->user_data,0,x,y,w,30,focus!=0&&*c->focus==focus,*c->origin_x,*c->origin_y);}
static void num(const PharaohScenarioGoalsLive*c,int32_t value,int32_t x,int32_t y,int32_t w){c->number_centered(c->user,value,'@',c->suffix,x,y,w,*c->normal_font,0);}
static void date(const PharaohScenarioGoalsLive*c,const volatile int32_t*value,int32_t x,int32_t y){
    const PharaohWindowDrawOperations*d=c->draw;
    *c->text_width=0;
    d->number(d->user_data,*value,'+',c->suffix,add(x,0x1a4),y,*c->normal_font,0,*c->origin_x,*c->origin_y);
    c->year(c->user,0,add(*c->start_year,*value),add(add(x,0x1ae),*c->text_width),y,*c->normal_font,0);
}
void pharaoh_scenario_goals_draw_live(const PharaohScenarioGoalsLive*c){
    const PharaohWindowDrawOperations*d=c->draw;
    int32_t x=add(*c->origin_x,16),y=add(*c->origin_y,32);
    int32_t left=add(x,0x12c),right=add(x,0x190),lx=add(x,0x32);
    d->panel(d->user_data,x,y,38,28);
    label(c,48,add(x,10),add(y,10),*c->title_font);
    center(c,13,3,x,add(y,0x1a8),608);
    label(c,107,lx,add(y,0x45),*c->normal_font);
    border(c,left,add(y,0x3c),80,15);center(c,18,*c->scenario_mode,left,add(y,0x45),80);
    border(c,right,add(y,0x3c),180,16);num(c,*c->goal_phase,right,add(y,0x45),180);
    label(c,210,lx,add(y,0x6d),*c->normal_font);
    border(c,left,add(y,0x64),80,17);num(c,*c->goal_count,left,add(y,0x6d),80);
    int32_t extra=*c->goal_count>1?20:0;
    border(c,right,add(y,0x64),180,18);center(c,29,add(*c->goal_type,extra),right,add(y,0x6d),180);
    label(c,50,lx,add(y,0x95),*c->normal_font);
    border(c,left,add(y,0x8c),80,1);center(c,18,*c->scenario_mode?0:c->goal_flags[0],left,add(y,0x95),80);
    border(c,right,add(y,0x8c),180,2);num(c,*c->goal_population,right,add(y,0x95),180);
    label(c,51,lx,add(y,0xbd),*c->normal_font);
    border(c,left,add(y,0xb4),80,3);
    /* Native hidden label is deliberately moved 1600 pixels down. */
    if(*c->scenario_mode)center(c,18,0,left,add(y,0x6fd),80);
    else center(c,18,c->goal_flags[1],left,add(y,0xbd),80);
    border(c,right,add(y,0xb4),180,4);num(c,*c->goal_prosperity,right,add(y,0xbd),180);
    label(c,52,lx,add(y,0xe5),*c->normal_font);
    border(c,left,add(y,0xdc),80,0);
    /* Font is captured before native goal count call. */
    int32_t font=*c->normal_font;int32_t count=c->goal_text_count(c->user);
    c->number_centered(c->user,count,'@',c->suffix,left,add(y,0xe5),80,font,0);
    border(c,right,add(y,0xdc),180,6);center(c,44,201,right,add(y,0xe5),180);
    label(c,53,lx,add(y,0x10d),*c->normal_font);
    border(c,left,add(y,0x104),80,7);center(c,18,*c->scenario_mode?0:c->goal_flags[3],left,add(y,0x10d),80);
    border(c,right,add(y,0x104),180,8);num(c,*c->goal_rating,right,add(y,0x10d),180);
    label(c,54,lx,add(y,0x135),*c->normal_font);
    border(c,left,add(y,0x12c),80,9);center(c,18,*c->scenario_mode?0:*c->date_goal_1_enabled,left,add(y,0x135),80);
    border(c,right,add(y,0x12c),180,10);date(c,c->date_goal_1,x,add(y,0x135));
    label(c,55,lx,add(y,0x15d),*c->normal_font);
    border(c,left,add(y,0x154),80,11);center(c,18,*c->scenario_mode?0:*c->date_goal_2_enabled,left,add(y,0x15d),80);
    border(c,right,add(y,0x154),180,12);date(c,c->date_goal_2,x,add(y,0x15d));
    label(c,56,lx,add(y,0x185),*c->normal_font);
    border(c,left,add(y,0x17c),80,13);center(c,18,*c->scenario_mode?0:*c->final_goal_enabled,left,add(y,0x185),80);
    border(c,right,add(y,0x17c),180,14);num(c,*c->final_goal,right,add(y,0x185),180);
}
