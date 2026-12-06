#include "pharaoh/ui/scenario_general_panel_live.h"

static int32_t add(int32_t a, int32_t b) { return (int32_t)((uint32_t)a + (uint32_t)b); }
static void language(const PharaohScenarioGeneralPanelLive *c, int32_t entry, int32_t x, int32_t y, int32_t font) {
    pharaoh_ui_text_draw_language(c->text, c->font_by_id(c->user,font),44,entry,x,y,font,0,*c->origin_x,*c->origin_y);
}
static void centered(const PharaohScenarioGeneralPanelLive *c,int32_t group,int32_t entry,int32_t x,int32_t y,int32_t width) {
    int32_t font=*c->normal_font;
    pharaoh_ui_text_draw_centered_language(c->text,c->font_by_id(c->user,font),group,entry,x,y,width,font,0,*c->origin_x,*c->origin_y);
}
static void border(const PharaohScenarioGeneralPanelLive *c,int32_t x,int32_t y,int32_t focus) {
    pharaoh_info_layout_draw_border(c->border,1,x,y,200,30,*c->focus==focus,*c->origin_x,*c->origin_y);
}
static void year(const PharaohScenarioGeneralPanelLive *c,int32_t value,int32_t x,int32_t y,int32_t font) {
    pharaoh_bitmap_text_draw_year_native(c->font_by_id(c->user,font),c->drawing,c->selection,c->scratch_text,0,value,x,y,font,0);
}
static void number(const PharaohScenarioGeneralPanelLive *c,int32_t value,int32_t x,int32_t y) {
    pharaoh_bitmap_text_draw_number_centered_native(c->number,c->scratch_text,value,'@',c->number_suffix,x,y,200,*c->normal_font,0);
}
/* 0x00532920: screen geometry is captured on entry; clipping origin, fonts,
 * selection and scenario data are re-read between drawing calls. */
void pharaoh_scenario_general_panel_live(const PharaohScenarioGeneralPanelLive *c) {
    const int32_t ox=*c->origin_x, oy=*c->origin_y;
    const int32_t label_x=add(ox,32), input_x=add(ox,262);
    pharaoh_panel_frame_draw_native(c->panel,ox,oy,30,34);
    language(c,0x58,label_x,add(oy,12),*c->title_font);
    centered(c,13,3,add(ox,12),add(oy,507),480);
    language(c,0x6c,label_x,add(oy,52),*c->normal_font);
    border(c,input_x,add(oy,52),7);
    centered(c,32,*c->scenario_kind,input_x,add(oy,60),200);
    language(c,0x59,label_x,add(oy,92),*c->normal_font);
    border(c,input_x,add(oy,92),1);
    year(c,*c->start_year,add(ox,314),add(oy,96),*c->title_font);
    language(c,0x27,label_x,add(oy,132),*c->normal_font);
    border(c,input_x,add(oy,132),2);
    number(c,*c->initial_funds,input_x,add(oy,140));
    language(c,0x44,label_x,add(oy,172),*c->normal_font);
    border(c,input_x,add(oy,172),3);
    number(c,*c->field_784c94,input_x,add(oy,180));
    for(int32_t i=0;i<3;++i) {
        const int32_t y=add(oy,212+40*i), value_y=add(y,8);
        language(c,0x5b+i,label_x,y,*c->normal_font);
        border(c,input_x,y,4+i);
        *c->text_width=0;
        int32_t font=*c->normal_font;
        pharaoh_ui_text_draw_number(c->text,c->font_by_id(c->user,font),c->year_offsets[i],'+',c->number_suffix,add(ox,277),value_y,font,0,*c->origin_x,*c->origin_y);
        year(c,add(*c->start_year,c->year_offsets[i]),add(add(ox,287),*c->text_width),value_y,*c->normal_font);
    }
    language(c,0xb1,label_x,add(oy,332),*c->normal_font);
    border(c,input_x,add(oy,332),8);
    *c->text_width=0;
    number(c,*c->field_784ddc,input_x,add(oy,340));
    language(c,0xca,label_x,add(oy,372),*c->normal_font);
    border(c,input_x,add(oy,372),9);
    centered(c,0x97,*c->field_784f08,input_x,add(oy,380),200);
    language(c,0xcb,label_x,add(oy,412),*c->normal_font);
    border(c,input_x,add(oy,412),10);
    centered(c,0x98,*c->field_784f0c,input_x,add(oy,420),200);
}
