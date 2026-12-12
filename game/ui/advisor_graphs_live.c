#include "pharaoh/ui/advisor_graphs_live.h"
#include "pharaoh/population/age_counts.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/monuments/provision_kinds.h"
static int32_t sar32(int32_t v,int32_t s){unsigned n=(uint32_t)s&31u;return v<0?(int32_t)~((~(uint32_t)v)>>n):(int32_t)((uint32_t)v>>n);}
static const PharaohScenarioPlayerRuntime *graph_player(const PharaohAdvisorGraphsLive *c){return (const PharaohScenarioPlayerRuntime *)(const void *)c->players+*c->player;}
static int32_t graph_value(const PharaohAdvisorGraphsLive *c,int wide,int32_t i){return wide?graph_player(c)->tier_population[i]:graph_player(c)->people_at_age[i];}
static void number(const PharaohAdvisorGraphsLive *c,int32_t v,int32_t x,int32_t y,int32_t w){pharaoh_bitmap_text_draw_number_centered_native(c->number,c->scratch,v,0x40,c->suffix,x,y,w,*c->font_id,0);}
static void graph(PharaohAdvisorGraphsLive *c,int wide,int32_t large,int32_t x,int32_t y){
    int32_t count=wide?20:100,max=0;
    for(int32_t i=0;i<count;i++){int32_t v=graph_value(c,wide,i);if(v>max)max=v;}
    pharaoh_population_graph_scale(max,c->scale,c->shift);
    if(large){
        number(c,*c->scale,x-66,y-3,60);number(c,*c->scale/2,x-66,y+96,60);number(c,0,x-66,y+196,60);
        if(wide){
            pharaoh_ui_text_draw_centered_language(c->text,c->font,55,9,x-80,y+210,200,*c->font_id,0,*c->origin_x,*c->origin_y);
            pharaoh_ui_text_draw_centered_language(c->text,c->font,55,10,x+280,y+210,200,*c->font_id,0,*c->origin_x,*c->origin_y);
        }else for(int32_t i=0;i<=100;i+=10)number(c,i,x-22+4*i,y+210,40);
        int32_t shift=*c->shift;*c->clip_bottom=y+200;
        for(int32_t i=0;i<count;i++){
            int32_t v=graph_value(c,wide,i);v=shift==-1?(int32_t)((uint32_t)v*2u):sar32(v,shift);
            if(v>0){pharaoh_image_draw(c->drawing,*c->image_base+(wide?0:2),x+i*(wide?20:4),y-v+200);shift=*c->shift;}
        }
        *c->clip_bottom=*c->screen_height;
    }else{
        *c->shift=(int32_t)((uint32_t)*c->shift+2u);
        for(int32_t i=0;i<count;i++){
            int32_t v=sar32(graph_value(c,wide,i),*c->shift);
            if(v>0){if(wide)pharaoh_graphics_fill_rect(c->graphics,x+5*i,y-v+50,4,v+1,0xf800);else pharaoh_graphics_draw_line(c->graphics,x+i,y-v+50,x+i,y+50,0xf800);}
        }
    }
}
void pharaoh_advisor_draw_population_age_graph(PharaohAdvisorGraphsLive *c,int32_t large,int32_t x,int32_t y){graph(c,0,large,x,y);}
void pharaoh_advisor_draw_population_age_group_graph(PharaohAdvisorGraphsLive *c,int32_t large,int32_t x,int32_t y){graph(c,1,large,x,y);}
void pharaoh_advisor_draw_provision_panel(PharaohAdvisorPanelLive *c){
    int32_t x=*c->origin_x,y=*c->origin_y,stage=5-*c->animation;
    *c->x=x;*c->y=y;*c->width=40;*c->height=27;
    if(stage>=5)return;
    if(stage>0){pharaoh_graphics_draw_rect(c->graphics,x+stage*16,y+stage*8,(40-2*stage)*16,(27-2*stage)*16,0);return;}
    pharaoh_panel_frame_draw_native(c->panel,x,y,40,27);
    pharaoh_info_layout_draw_inner_panel(c->layout,*c->x+32,*c->y+53,36,14,*c->origin_x,*c->origin_y);
    pharaoh_image_draw(c->drawing,*c->title_image+12,*c->x+10,*c->y+10);
    *c->text_width=0;
    pharaoh_ui_text_draw_language(c->text,c->font_title,199,0,*c->x+60,*c->y+12,*c->font_title_id,0,*c->origin_x,*c->origin_y);
    if(pharaoh_monument_count_provision_kinds(c->provision_amounts,0))pharaoh_ui_text_draw_language(c->text,c->font_small,199,3,*c->text_width+*c->x+60,*c->y+30,*c->font_small_id,0,*c->origin_x,*c->origin_y);
    else pharaoh_ui_text_draw_language(c->text,c->font_body,199,12,*c->x+84,*c->y+140,*c->font_body_id,0,*c->origin_x,*c->origin_y);
}
static PharaohScenarioPlayerRuntime *religion_player(PharaohAdvisorPanelLive *c){return (PharaohScenarioPlayerRuntime *)(void *)c->players+*c->player;}
void pharaoh_advisor_draw_religion_panel(PharaohAdvisorPanelLive *c){
    pharaoh_panel_frame_draw_native(c->panel,*c->x+48,*c->y+48,34,20);
    for(int32_t i=0;i<5;i++){
        int32_t dx=i*100;
        if(c->god_available[i]==0){
            PharaohScenarioPlayerRuntime *p=religion_player(c);if(p->festival_god_choice==i)p->festival_god_choice=i+1;
            pharaoh_image_draw(c->drawing,*c->religion_image+16+i,*c->x+dx+70,*c->y+96);
            pharaoh_unit_panel_grey_rect(c->unit_panel,*c->x+dx+75,*c->y+101,72,82,0);
        }else if(religion_player(c)->festival_god_choice==i){
            pharaoh_info_layout_draw_border(c->layout,1,*c->x+dx+66,*c->y+92,90,100,1,*c->origin_x,*c->origin_y);
            pharaoh_image_draw(c->drawing,*c->religion_image+21+i,*c->x+dx+70,*c->y+96);
        }else pharaoh_image_draw(c->drawing,*c->religion_image+16+i,*c->x+dx+70,*c->y+96);
    }
    int32_t god=religion_player(c)->festival_god_choice;
    if(god<5)pharaoh_ui_text_draw_centered_language(c->text,c->font_title,58,god+25,*c->x+48,*c->y+60,544,*c->font_title_id,0,*c->origin_x,*c->origin_y);
    c->draw_religion_details(c->user_data);
    *c->text_width=0;
    pharaoh_ui_text_draw_language(c->text,c->font_small,58,religion_player(c)->festival_size_choice+30,*c->x+180,*c->y+322,*c->font_small_id,0,*c->origin_x,*c->origin_y);
}
