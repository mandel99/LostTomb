#include "pharaoh/ui/advisor_panels_live.h"
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t sar(int32_t v,int32_t s){uint32_t n=(uint32_t)s&31u,u=(uint32_t)v;if(!n)return v;return (int32_t)((u>>n)|((v<0?UINT32_MAX:0u)<<(32u-n)));}
static int32_t sample(const PharaohHistoryGraphLive *c,int32_t n,int32_t i){return pharaoh_population_history_at_month(c->histories[*c->graph->player],n,i);}
void pharaoh_advisor_population_history_live(const PharaohHistoryGraphLive *c,int32_t large,int32_t x,int32_t y){
    PharaohAdvisorGraphsLive *g=c->graph;
    int32_t count=c->calendar->players[*c->calendar->current_player].recorded_months;
    int32_t n=count<=20?20:count<=40?40:count<=100?100:count<=200?200:400;
    if(!large)n=n<=40?20:100;
    int32_t max=0;
    for(int32_t i=0;i<n;++i){int32_t v=sample(c,n,i);if(v>max)max=v;}
    pharaoh_population_graph_scale(max,g->scale,g->shift);
    if(!large){
        *g->shift=add(*g->shift,2);
        for(int32_t i=0;i<n;++i){int32_t v=sar(sample(c,n,i),*g->shift);if(v>0){
            if(n==20)pharaoh_graphics_fill_rect(g->graphics,add(x,i*5),add(sub(y,v),50),4,add(v,1),0xf800);
            else pharaoh_graphics_draw_line(g->graphics,add(x,i),add(sub(y,v),50),add(x,i),add(y,50),0xf800);
        }}return;
    }
    pharaoh_bitmap_text_draw_number_centered_native(g->number,g->scratch,*g->scale,'@',g->suffix,add(x,-66),add(y,-3),60,*g->font_id,0);
    pharaoh_bitmap_text_draw_number_centered_native(g->number,g->scratch,*g->scale/2,'@',g->suffix,add(x,-66),add(y,96),60,*g->font_id,0);
    pharaoh_bitmap_text_draw_number_centered_native(g->number,g->scratch,0,'@',g->suffix,add(x,-66),add(y,196),60,*g->font_id,0);
    pharaoh_population_graph_dates(c->calendar,n);
    int32_t yy=add(y,210);
    *c->text_width=0;
    pharaoh_ui_text_draw_language(g->text,g->font,25,c->calendar->dates->start_month,add(x,-20),yy,*g->font_id,0,*g->origin_x,*g->origin_y);
    c->year(c->user,0,c->calendar->dates->start_year,add(add(x,-20),*c->text_width),yy,*g->font_id,0);
    *c->text_width=0;
    pharaoh_ui_text_draw_language(g->text,g->font,25,c->calendar->dates->end_month,add(x,380),yy,*g->font_id,0,*g->origin_x,*g->origin_y);
    c->year(c->user,0,c->calendar->dates->end_year,add(add(x,380),*c->text_width),yy,*g->font_id,0);
    *g->clip_bottom=add(y,200);
    for(int32_t i=0;i<n;++i){int32_t v=sample(c,n,i);v=*g->shift==-1?(int32_t)((uint32_t)v<<1):sar(v,*g->shift);
        if(v>0){int32_t top=add(sub(y,v),200);
            if(n==400)pharaoh_graphics_draw_line(g->graphics,add(x,i),top,add(x,i),add(y,199),0xf800);
            else {int32_t variant=n==20?0:n==40?1:n==100?2:3;pharaoh_image_draw(g->drawing,add(*g->image_base,variant),add(x,i*(400/n)),top);}
        }}
    *g->clip_bottom=*g->screen_height;
}
#define X(v) add(*c->x,(v))
#define Y(v) add(*c->y,(v))
#define P (*c->player)
#define O *c->origin_x,*c->origin_y
#define LANG(g,e,x,y,f) c->language(c->user,g,e,X(x),Y(y),f,0,O)
#define NUM(v,s,x,y) c->number(c->user,v,'@',s,X(x),Y(y),*c->body_font,0,O)
#define BORDER(x,y,w,h,sel) c->border(c->user,0,X(x),Y(y),w,h,sel,O)
#define CENTER(e,x,y,w) c->centered(c->user,52,e,X(x),Y(y),w,*c->body_font,0,O)
void pharaoh_advisor_political_controls_live(const PharaohPoliticalPanelLive *c){
    if(*c->mode<=5)return;
    c->inner(c->user,X(64),Y(324),32,6,O);
    LANG(32,*c->player_views[P].title,72,338,*c->title_font);
    *c->text_width=0;LANG(52,1,72,372,*c->body_font);
    NUM(*c->player_views[P].savings,c->savings_suffix,add(80,*c->text_width),372);
    *c->text_width=0;NUM(*c->player_views[P].field_4784,c->empty_suffix,250,372);
    LANG(52,79,add(250,*c->text_width),372,*c->body_font);
    BORDER(320,352,250,20,*c->focus==1);CENTER(2,320,357,250);
    if(!*c->player_views[P].field_499c){LANG(52,78,100,398,*c->body_font);}else{
        BORDER(70,393,500,20,*c->focus==2);*c->text_width=0;
        LANG(52,add(*c->player_views[P].field_2c9c,4),120,398,*c->body_font);
        NUM(*c->player_views[P].field_2c98,c->empty_suffix,add(120,*c->text_width),398);
        LANG(52,3,add(120,*c->text_width),398,*c->body_font);
    }
    BORDER(320,330,250,20,*c->focus==3);CENTER(49,320,335,250);
    for(int32_t i=0;i<5;++i){int32_t focus=*c->focus==i+4;if(c->available(c->user,i)){BORDER(38,96+42*i,560,40,focus);}}
}
