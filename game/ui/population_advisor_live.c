#include "pharaoh/ui/population_advisor_live.h"
#include <stdint.h>
#include "pharaoh/scenario/player_record.h"
static int32_t add(int32_t x,int32_t y){return (int32_t)((uint32_t)x+(uint32_t)y);}
static const PharaohScenarioPlayerRuntime *player(const PharaohPopulationAdvisorLive *c){
    return (const PharaohScenarioPlayerRuntime *)(const void *)c->players+*c->current_player;
}
static int32_t x(const PharaohPopulationAdvisorLive *c,int32_t off){return add(*c->g->panel_x,off);}
static int32_t y(const PharaohPopulationAdvisorLive *c,int32_t off){return add(*c->g->panel_y,off);}
static void text(const PharaohPopulationAdvisorLive *c,int32_t group,int32_t entry,int32_t dx,int32_t dy,int32_t font){
    const PharaohWindowGlobals *g=c->g;const PharaohWindowDrawOperations *o=c->draw;
    o->text(o->user_data,group,entry,x(c,dx),y(c,dy),font,0,*g->origin_x,*g->origin_y);
}
static void label(const PharaohPopulationAdvisorLive *c,int32_t entry,int32_t dx,int32_t dy,int32_t width){
    const PharaohWindowGlobals *g=c->g;const PharaohWindowDrawOperations *o=c->draw;
    o->centered(o->user_data,0x37,entry,x(c,dx),y(c,dy),width,g->fonts[PHARAOH_FONT_NORMAL],0,*g->origin_x,*g->origin_y);
}
static void number(const PharaohPopulationAdvisorLive *c,int32_t value,int32_t dx,int32_t dy,int32_t font){
    const PharaohWindowGlobals *g=c->g;const PharaohWindowDrawOperations *o=c->draw;
    o->number(o->user_data,value,0x40,c->suffix,x(c,dx),y(c,dy),font,0,*g->origin_x,*g->origin_y);
}
static void amount(const PharaohPopulationAdvisorLive *c,int32_t entry,int32_t value,int32_t dx,int32_t dy){
    c->amount(c->user,8,entry,value,x(c,dx),y(c,dy),c->g->fonts[PHARAOH_FONT_HEADING],0);
}
static void graph(const PharaohPopulationAdvisorLive *c,int32_t kind,int32_t large,int32_t dx,int32_t dy){
    void *u=c->user;
    if(kind==0)c->graph_age(u,large,x(c,dx),y(c,dy));
    else if(kind==1)c->graph_census(u,large,x(c,dx),y(c,dy));
    else c->graph_history(u,large,x(c,dx),y(c,dy));
}
static void migration_detail(const PharaohPopulationAdvisorLive *c){
    const PharaohWindowGlobals *g=c->g;
    /* Native performs six separate checks, so the callback can change the reason. */
    static const int32_t entries[]={0x15,0x16,0x17,0x18,0x20,0x21};
    for(int i=0;i<6;i++)if(player(c)->no_immigration_cause==i)text(c,0x37,entries[i],add(0x4b,*g->text_width),0x18c,g->fonts[PHARAOH_FONT_HEADING]);
}
void pharaoh_population_advisor_draw_live(const PharaohPopulationAdvisorLive *c){
    const PharaohWindowGlobals *g=c->g;const PharaohWindowDrawOperations *o=c->draw;void *u=o->user_data;
    int32_t ox=*g->origin_x,oy=*g->origin_y,gap=(int32_t)(5u-(uint32_t)*g->open_ticks);
    *g->panel_x=ox;*g->panel_y=oy;*g->panel_width=40;*g->panel_height=27;
    if(gap>=5)return;
    if(gap>0){o->rect(u,add(ox,16*gap),add(oy,8*gap),(40-2*gap)*16,(27-2*gap)*16,0);return;}
    o->panel(u,ox,oy,40,27);
    o->sprite(u,add(*c->portrait,5),x(c,10),y(c,10));
    int32_t mode=*c->mode;
    if(mode>=0)text(c,0x37,mode<2?0:mode<4?1:2,60,12,g->fonts[PHARAOH_FONT_TITLE]);
    o->sprite(u,add(*c->graph_background,14),x(c,56),y(c,60));
    o->border(u,0,x(c,501),y(c,60),106,57,0,*g->origin_x,*g->origin_y);
    o->border(u,0,x(c,501),y(c,160),106,57,0,*g->origin_x,*g->origin_y);
    mode=*c->mode;
    if(mode>=0&&mode<6){
        /* Three graph callbacks, all six orderings; main graph caption uses 6..8. */
        static const uint8_t order[6][3]={{0,1,2},{0,2,1},{1,0,2},{1,2,0},{2,0,1},{2,1,0}};
        static const uint8_t captions[6][3]={{6,4,5},{6,5,4},{7,3,5},{7,5,3},{8,3,4},{8,4,3}};
        label(c,captions[mode][0],60,280,400);label(c,captions[mode][1],504,120,100);label(c,captions[mode][2],504,220,100);
        graph(c,order[mode][0],1,64,64);graph(c,order[mode][1],0,505,63);graph(c,order[mode][2],0,505,163);
    }
    o->inner_panel(u,x(c,48),y(c,305),34,7,*g->origin_x,*g->origin_y);
    static const int32_t bullet_y[]={0x136,0x158,0x16a,0x17c,0x18e};
    for(unsigned i=0;i<sizeof bullet_y/sizeof bullet_y[0];i++)o->sprite(u,*c->bullet,x(c,56),y(c,bullet_y[i]));
    int32_t ratio=0;
    if(player(c)->population!=0){
        int32_t numerator=(int32_t)((uint32_t)c->food_supply(c->user)*100u),denominator=player(c)->population;
        if(denominator==0||(numerator==INT32_MIN&&denominator==-1)){c->divide_fault(c->user);return;}
        ratio=numerator/denominator;
    }
    int32_t supply=c->food_supply(c->user),font=g->fonts[PHARAOH_FONT_F94],entry;
    if(ratio>150)entry=0x33;else if(ratio>110)entry=0x30;else if(ratio>95)entry=0x2d;
    else if(ratio>85)entry=0x2a;else if(ratio>70){entry=0x27;font=g->fonts[PHARAOH_FONT_HEADING];}
    else{entry=0x24;font=g->fonts[PHARAOH_FONT_HIGHLIGHT];}
    int32_t delta=player(c)->migration_percentage;if(delta<0)entry++;else if(delta>0)entry+=2;
    *g->text_width=0;text(c,0x37,0x22,75,0x134,g->fonts[PHARAOH_FONT_F94]);
    number(c,supply,add(75,*g->text_width),0x134,g->fonts[PHARAOH_FONT_F94]);
    text(c,0x37,0x23,add(75,*g->text_width),0x134,g->fonts[PHARAOH_FONT_F94]);
    text(c,0x37,entry,75,0x144,font);
    if(*c->scenario_no_food!=0)text(c,0x37,0xb,75,0x156,g->fonts[PHARAOH_FONT_HEADING]);
    else{
        *g->text_width=0;amount(c,6,(int32_t)player(c)->staffed_granaries,75,0x156);
        int32_t food=(int32_t)player(c)->food_months;
        if(food>0){text(c,0x37,0xc,add(75,*g->text_width),0x156,g->fonts[PHARAOH_FONT_HEADING]);amount(c,4,(int32_t)player(c)->food_months,add(75,*g->text_width),0x156);}
        else{int32_t workers=(int32_t)player(c)->food_stored_total;entry=workers>player(c)->food_monthly_need/2?0xd:workers<=0?0xe:0xf;text(c,0x37,entry,add(75,*g->text_width),0x156,g->fonts[PHARAOH_FONT_HEADING]);}
    }
    int32_t pop=player(c)->room_in_houses;*g->text_width=0;
    text(c,0x37,0x10,75,0x168,g->fonts[PHARAOH_FONT_HEADING]);number(c,pop,add(75,*g->text_width),0x168,g->fonts[PHARAOH_FONT_HEADING]);
    text(c,0x37,0x11,add(75,*g->text_width),0x168,g->fonts[PHARAOH_FONT_HEADING]);
    int32_t migration=player(c)->migration_state;
    if(migration==0){
        *g->text_width=0;
        if(add(player(c)->kingdom_soldiers_present,player(c)->enemy_presence_ticks)>3){text(c,0x37,0x1a,75,0x17a,g->fonts[PHARAOH_FONT_HEADING]);*g->text_width=0;text(c,0x3d,0x2b,75,0x18c,g->fonts[PHARAOH_FONT_HEADING]);return;}
        int32_t count=player(c)->migration_newcomers;
        if(count>4){text(c,0x37,0x19,75,0x17a,g->fonts[PHARAOH_FONT_HEADING]);*g->text_width=0;number(c,player(c)->migration_newcomers,75,0x18c,g->fonts[PHARAOH_FONT_HEADING]);text(c,0x37,0x12,add(75,*g->text_width),0x18c,g->fonts[PHARAOH_FONT_HEADING]);return;}
        if(player(c)->refused_immigrants_today!=0||player(c)->room_in_houses<1){text(c,0x37,0x19,75,0x17a,g->fonts[PHARAOH_FONT_HEADING]);*g->text_width=0;text(c,0x37,0x14,75,0x18c,g->fonts[PHARAOH_FONT_HEADING]);return;}
        if(player(c)->migration_percentage>79){text(c,0x37,0x19,75,0x17a,g->fonts[PHARAOH_FONT_HEADING]);*g->text_width=0;number(c,player(c)->migration_newcomers,75,0x18c,g->fonts[PHARAOH_FONT_HEADING]);text(c,0x37,player(c)->migration_newcomers==1?0x13:0x12,add(75,*g->text_width),0x18c,g->fonts[PHARAOH_FONT_HEADING]);return;}
        text(c,0x37,0x1a,75,0x17a,g->fonts[PHARAOH_FONT_HEADING]);*g->text_width=0;migration_detail(c);
    }else if(migration==1){text(c,0x37,0x1a,75,0x17a,g->fonts[PHARAOH_FONT_HEADING]);migration_detail(c);}
    else c->multiline(c->user,0x37,migration==2?0x1e:0x1f,x(c,75),y(c,0x17a),496,g->fonts[PHARAOH_FONT_HEADING],0,*g->origin_x,*g->origin_y);
}
