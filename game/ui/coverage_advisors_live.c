#include "pharaoh/ui/coverage_advisors_live.h"
static int32_t add(int32_t a,int32_t b) {return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t mul(int32_t a,int32_t b) {return (int32_t)((uint32_t)a*(uint32_t)b);}
static const PharaohScenarioPlayerRuntime *player(const PharaohCoverageAdvisorLive *c) {return &c->players[*c->current_player];}
static void label(const PharaohCoverageAdvisorLive *c,int32_t group,int32_t entry,int32_t x,int32_t y,int32_t font) {
    pharaoh_ui_text_draw_language(c->text,c->font_by_id(c->user,font),group,entry,add(*c->left,x),add(*c->top,y),font,0,*c->origin_x,*c->origin_y);
}
static void centered(const PharaohCoverageAdvisorLive *c,int32_t group,int32_t entry,int32_t x,int32_t y,int32_t width) {
    int32_t font=*c->small_font;
    pharaoh_ui_text_draw_centered_language(c->text,c->font_by_id(c->user,font),group,entry,add(*c->left,x),add(*c->top,y),width,font,0,*c->origin_x,*c->origin_y);
}
static void number(const PharaohCoverageAdvisorLive *c,int32_t value,int32_t x,int32_t y) {
    pharaoh_bitmap_text_draw_number_centered_native(c->number,c->scratch_text,value,'@',c->suffix,add(*c->left,x),add(*c->top,y),100,*c->small_font,0);
}
static void amount(const PharaohCoverageAdvisorLive *c,int32_t value,int32_t x,int32_t y) {
    int32_t font=*c->small_font;
    pharaoh_ui_text_draw_number(c->text,c->font_by_id(c->user,font),value,'@',c->suffix,add(*c->left,x),add(*c->top,y),font,0,*c->origin_x,*c->origin_y);
}
static void multiline(const PharaohCoverageAdvisorLive *c,int32_t group,int32_t entry,int32_t y) {
    int32_t font=*c->normal_font;
    pharaoh_info_ui_draw_multiline(c->layout,c->wrapped,c->font_by_id(c->user,font),group,entry,add(*c->left,60),add(*c->top,y),512,font,0,*c->origin_x,*c->origin_y);
}
static void inner(const PharaohCoverageAdvisorLive *c,int32_t y,int32_t height) {
    pharaoh_info_layout_draw_inner_panel(c->layout,add(*c->left,32),add(*c->top,y),36,height,*c->origin_x,*c->origin_y);
}
static int begin(const PharaohCoverageAdvisorLive *c,int32_t height,int32_t icon,int32_t group) {
    int32_t step=add(5,mul(*c->animation,-1));
    int32_t x=*c->origin_x,y=*c->origin_y;
    *c->left=x;*c->top=y;*c->width=40;*c->height=height;
    if(step>=5) return 0;
    if(step>0) {
        pharaoh_graphics_draw_rect(c->graphics,add(x,step*16),add(y,step*8),(40-2*step)*16,(height-2*step)*16,0);
        return 0;
    }
    pharaoh_panel_frame_draw_native(c->panel,x,y,40,height);
    pharaoh_image_draw(c->images,add(*c->image_base,icon),add(*c->left,10),add(*c->top,10));
    label(c,group,0,60,12,*c->title_font);
    return 1;
}
static int32_t coverage_text(int32_t value,int32_t zero,int32_t low,int32_t full) {return value==0?zero:value>=100?full:add(value/10,low);}
void pharaoh_advisor_education_coverage_live(const PharaohCoverageAdvisorLive *c) {
    if(!begin(c,16,7,0x39)) return;
    *c->text_width=0;
    label(c,0x39,1,180,86,*c->normal_font);
    label(c,0x39,2,290,86,*c->normal_font);
    label(c,0x39,3,478,86,*c->normal_font);
    inner(c,100,3);
    static const int32_t indices[2]={51,53}; /* (705808/705810 - 70573C)/4 */
    static const int32_t factors[2]={300,800};
    for(int32_t i=0;i<2;++i) {
        int32_t y=105+i*20;
        label(c,0x39,28+i,40,y,*c->small_font);
        number(c,c->service_counts[indices[i]],150,y);
        *c->text_width=0;
        amount(c,mul(c->service_counts[indices[i]],factors[i]),280,y);
        label(c,0x39,i?6:4,add(280,*c->text_width),y,*c->small_font);
        centered(c,0x39,coverage_text(c->coverage[5+i],7,8,18),420,y,200);
    }
    const PharaohScenarioPlayerRuntime *p=player(c);
    int32_t mode=p->education_demand,a=p->houses_requiring_school,b=p->houses_requiring_library,entry;
    if(mode==1) entry=19+(a!=0);
    else if(mode==2) entry=21+(b!=0);
    else if(mode==3) entry=23;
    else if(!a) entry=24;
    else if(!b) entry=25+(c->coverage[5]<100);
    else entry=c->coverage[5]<=c->coverage[6]?26:27;
    multiline(c,0x39,entry,180);
}
void pharaoh_advisor_entertainment_coverage_live(const PharaohCoverageAdvisorLive *c) {
    c->update_entertainment(c->user,0);
    c->calculate_culture(c->user);
    if(!begin(c,19,8,0x3a)) return;
    label(c,0x3a,1,180,42,*c->normal_font);
    label(c,0x3a,55,180,62,*c->normal_font);
    label(c,0x3a,2,260,62,*c->normal_font);
    label(c,0x3a,3,340,62,*c->normal_font);
    label(c,0x3a,4,480,62,*c->normal_font);
    inner(c,76,8);
    static const struct {int32_t index,label,factor;} rows[5]={
        {31,47,400},{30,48,700},{33,49,1200},{32,50,5000},{226,56,7500}};
    for(int32_t i=0;i<5;++i) {
        const PharaohScenarioPlayerRuntime *const shows=player(c);
        int32_t value=i<4?shows->venue_shows[i][0]:shows->festival_square_shows,y=80+i*24;
        label(c,0x3a,rows[i].label,40,y,*c->small_font);
        number(c,c->service_counts[rows[i].index],150,y);
        number(c,value,230,y);
        *c->text_width=0;
        amount(c,mul(c->service_counts[rows[i].index],rows[i].factor),340,y);
        label(c,0x3a,5,add(340,*c->text_width),y,*c->small_font);
        centered(c,0x3a,coverage_text(c->coverage[i],35,36,46),470,y,100);
    }
    const PharaohScenarioPlayerRuntime *p=player(c);
    int32_t count=p->houses_missing_more_entertainment,entry;
    if(count<p->houses_missing_entertainment) entry=10;
    else if(!count) entry=7+(p->entertainment_advice_flag!=0);
    else {
        int32_t mode=p->entertainment_advice_mode;
        entry=mode==0?9:mode==1?11:mode==2?12:mode==3?13:14;
    }
    multiline(c,0x3a,entry,220);
}
