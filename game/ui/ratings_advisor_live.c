#include "pharaoh/ui/ratings_advisor_live.h"
#include "pharaoh/monuments/stages.h"
#include "pharaoh/scenario/player_record.h"
#include <stddef.h>

/* The executable uses 32-bit modular addition, including signed coordinates. */
static int32_t add(int32_t a,int32_t b) { return (int32_t)((uint32_t)a+(uint32_t)b); }
static int32_t sub(int32_t a,int32_t b) { return (int32_t)((uint32_t)a-(uint32_t)b); }
static const PharaohScenarioPlayerRuntime *player(const PharaohRatingsAdvisorLive *c)
{ return (const PharaohScenarioPlayerRuntime *)(const void *)c->players+*c->current_player; }
static int32_t rating(const PharaohRatingsAdvisorLive *c,int32_t index)
{
    const PharaohScenarioPlayerRuntime *p=player(c);
    switch(index){
    case 0: return p->culture_rating;
    case 1: return p->prosperity_rating;
    case 2: return p->monument_rating;
    default: return p->kingdom_rating;
    }
}
static int32_t font_group(const PharaohRatingsAdvisorLive *c,int32_t group)
{ return (int32_t)pharaoh_sprite_group_first_image(c->sprite_groups,group); }
static void text(const PharaohRatingsAdvisorLive *c,int32_t group,int32_t entry,int32_t dx,int32_t dy,int32_t font)
{
    const PharaohWindowGlobals *g=c->g;
    c->o->text(c->o->user_data,group,entry,add(*g->panel_x,dx),add(*g->panel_y,dy),font,0,*g->origin_x,*g->origin_y);
}
static void number(const PharaohRatingsAdvisorLive *c,int32_t value,int32_t dx,int32_t dy)
{
    const PharaohWindowGlobals *g=c->g;
    c->o->number(c->o->user_data,value,'@',c->suffix_general,add(*g->panel_x,dx),add(*g->panel_y,dy),g->fonts[PHARAOH_FONT_NORMAL],0,*g->origin_x,*g->origin_y);
}
static void rating_column(const PharaohRatingsAdvisorLive *c,int32_t index)
{
    const PharaohWindowGlobals *g=c->g;
    const PharaohWindowDrawOperations *o=c->o;
    int32_t x=add(*g->panel_x,80+120*index),y=add(*g->panel_y,0x126);
    int32_t value=rating(c,index);
    if(index==3) pharaoh_tab_strip_draw_tab(c->tabs,4);
    else o->border(o->user_data,0,x,sub(y,8),120,66,*g->focus==index+1,*g->origin_x,*g->origin_y);
    int32_t ox=*g->origin_x,oy=*g->origin_y;
    int32_t font=index<2?g->fonts[PHARAOH_FONT_NORMAL]:font_group(c,0x27b);
    o->centered(o->user_data,0x35,index+1,x,y,120,font,0,ox,oy);
    font=index==0?g->fonts[PHARAOH_FONT_TITLE]:font_group(c,0x280);
    c->number_centered(c->user,value,'@',c->suffix_centered,x,add(y,15),110,font,0);
    int enabled=c->goal_enabled[index]!=0;
    *g->text_width=0;
    ox=*g->origin_x;oy=*g->origin_y;
    font=(!enabled&&index==0)?g->fonts[PHARAOH_FONT_NORMAL]:font_group(c,0x27b);
    int32_t target=enabled?c->goals[index]:0;
    y=add(y,40);
    o->number(o->user_data,target,'@',c->suffix_goal,add(x,5),y,font,0,ox,oy);
    ox=*g->origin_x;oy=*g->origin_y;
    font=font_group(c,0x27b);
    o->text(o->user_data,0x35,5,add(add(x,5),*g->text_width),y,font,0,ox,oy);
    int32_t cap=!c->goal_enabled[index]||value>=c->goals[index];
    if(index==2 && !pharaoh_monument_resources_complete(c->stored_amounts,c->required_amounts)) cap=0;
    int32_t length=value<0?0:value>100?100:value;
    pharaoh_sprite_column_draw(c->columns,add(*g->panel_x,110+120*index),add(*g->panel_y,0x112),length,cap);
}
void pharaoh_ratings_advisor_draw_live(const PharaohRatingsAdvisorLive *c)
{
    const PharaohWindowGlobals *g=c->g;
    const PharaohWindowDrawOperations *o=c->o;
    int32_t x=*g->origin_x,y=*g->origin_y,gap=sub(5,*g->open_ticks);
    *g->panel_x=x; *g->panel_y=y; *g->panel_width=40; *g->panel_height=27;
    if(gap>=5) return;
    if(gap>0) {
        o->rect(o->user_data,add(x,16*gap),add(y,8*gap),(40-2*gap)*16,(27-2*gap)*16,0);
        return;
    }
    o->panel(o->user_data,x,y,40,27);
    o->sprite(o->user_data,add(*c->portrait_image,3),add(*g->panel_x,10),add(*g->panel_y,10));
    *g->text_width=0;
    text(c,0x35,0,60,12,g->fonts[PHARAOH_FONT_TITLE]);
    *g->text_width=0;
    text(c,0x35,6,280,17,g->fonts[PHARAOH_FONT_NORMAL]);
    number(c,player(c)->population,add(*g->text_width,280),17);
    if(*c->population_enabled!=0 && *c->scenario_mode==0) {
        *g->text_width=0;
        number(c,*c->population_goal,280,34);
        text(c,0x35,5,add(*g->text_width,280),34,g->fonts[PHARAOH_FONT_NORMAL]);
    }
    if(*c->house_goal!=0 && *c->scenario_mode==0) {
        *g->text_width=0;
        text(c,0x1d,add(*c->house_level,40),430,17,g->fonts[PHARAOH_FONT_NORMAL]);
        number(c,*c->house_count,add(*g->text_width,430),17);
        *g->text_width=0;
        number(c,*c->house_goal,430,34);
        text(c,0x35,5,add(*g->text_width,430),34,g->fonts[PHARAOH_FONT_NORMAL]);
    }
    o->sprite(o->user_data,*c->background_image,add(*g->panel_x,60),add(*g->panel_y,48));
    for(int32_t i=0;i<4;++i) rating_column(c,i);
    o->inner_panel(o->user_data,add(*g->panel_x,64),add(*g->panel_y,356),32,4,*g->origin_x,*g->origin_y);
    x=add(*g->panel_x,72); y=*g->panel_y;
    int32_t message_y=add(y,374),message=-1,title=-1,detail=-1,center=0;
    int32_t kind=player(c)->selected_rating;
    switch(kind) { /* Native switch table at 004F770C. */
        case 0: message_y=add(y,380);message=8;center=1;break;
        case 1: title=1;message=player(c)->culture_rating>90?65:add(player(c)->culture_explanation,9);break;
        case 2:
            title=2;
            if(player(c)->prosperity_rating>90) message=66;
            else {detail=add(player(c)->prosperity_trend,20);int32_t v=player(c)->prosperity_explanation;if(v) message=add(v,20);}
            break;
        case 3: title=3;message=player(c)->monument_rating>90?67:add(player(c)->monument_rating_reset,55);break;
        case 4: title=4;message=player(c)->kingdom_rating>90?68:add(player(c)->kingdom_explanation,32);break;
        default: break;
    }
    *g->text_width=0;
    if(title>=0) o->text(o->user_data,0x35,title,x,add(y,359),g->fonts[PHARAOH_FONT_HEADING],0,*g->origin_x,*g->origin_y);
    if(detail>=0) {
        int32_t ox=*g->origin_x,oy=*g->origin_y,font=font_group(c,0x27d);
        o->text(o->user_data,0x35,detail,add(add(*g->panel_x,72),*g->text_width),add(*g->panel_y,359),font,0,ox,oy);
    }
    *g->text_width=0;
    if(message>=0) {
        int32_t ox=*g->origin_x,oy=*g->origin_y,font=font_group(c,0x27d);
        if(center) o->centered(o->user_data,0x35,message,x,message_y,496,font,0,ox,oy);
        else c->multiline(c->user,0x35,message,x,message_y,496,font,0,ox,oy);
    }
}
