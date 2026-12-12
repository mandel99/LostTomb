#include "pharaoh/ui/window_extensions_live.h"
#include "pharaoh/scenario/player_record.h"
void pharaoh_sidebar_tooltips_live(const PharaohSidebarTooltipsLive *c)
{
    int32_t dy=*c->rows*16-40,dx=0;
    *c->active=1;
    for(int32_t i=0;i<15;++i) {
        if(!c->available[i]||!c->enabled[40+i]) continue;
        pharaoh_image_buttons_set_tooltip(*c->x+40+dx,*c->y+dy,c->buttons[i],1,40+i,*c->cursor_x,*c->cursor_y,c->hit);
        PharaohImageButtonRecord *button=c->buttons[i];
        if(pharaoh_image_buttons_handle_mouse(*c->x+40+dx,*c->y+dy,button,1,*c->trailing_trigger(button),c->input)) return;
        dx+=27;
    }
    *c->hover=0;
}
#define OX (*p->origin_x)
#define OY (*p->origin_y)
#define PX (*c->panel_x)
#define PY (*c->panel_y)
#define N (*p->font_normal)
#define T (*p->font_title)
static const PharaohBitmapFont *font(const PharaohPanelExtensions *p,int32_t id) { return p->resolve_font(p->font_context,id); }
static void language(const PharaohPanelExtensions *p,int32_t g,int32_t e,int32_t x,int32_t y,int32_t id)
{ pharaoh_ui_text_draw_language(p->text,font(p,id),g,e,x,y,id,0,OX,OY); }
static void centered(const PharaohPanelExtensions *p,int32_t g,int32_t e,int32_t x,int32_t y,int32_t w,int32_t id,uint16_t color)
{ pharaoh_ui_text_draw_centered_language(p->text,font(p,id),g,e,x,y,w,id,color,OX,OY); }
void pharaoh_ui_resource_availability_panel(const PharaohWindowExtensionsLive *c)
{
    const PharaohPanelExtensions *p=c->panel;
    pharaoh_city_resource_determine_available(c->availability);
    int32_t d=5-*c->animation;
    PX=OX; PY=OY; *c->panel_width=40; *c->panel_height=27;
    if(d>=5) return;
    if(d>0) { pharaoh_graphics_draw_rect(c->graphics,OX+d*16,OY+d*8,(40-2*d)*16,(27-2*d)*16,0); return; }
    pharaoh_panel_frame_draw_native(p->panel,OX,OY,40,27);
    pharaoh_image_draw(p->image,*c->resource_icon_base+4,PX+10,PY+10);
    language(p,0x36,0,PX+60,PY+12,T);
    if(!((const PharaohScenarioPlayerRuntime *)(const void *)p->players+*p->current_player)->resource_list_filter) language(p,0x36,1,PX+100,PY+38,N);
    else { language(p,0x36,0x16,PX+175,PY+38,N); language(p,0x36,0x17,PX+275,PY+38,N); }
}
void pharaoh_ui_empire_trade_window(const PharaohWindowExtensionsLive *c)
{
    const PharaohPanelExtensions *p=c->panel;
    const PharaohEmpireWindowState *e=c->empire;
    pharaoh_empire_window_draw_border(e,c->empire_ops);
    pharaoh_graphics_fill_rect(c->graphics,10,*e->screen_height-116,*e->screen_width-20,115,0xf73b);
    pharaoh_graphics_draw_raised_rect(c->graphics,10,*e->screen_height-116,*e->screen_width-20,115);
    int32_t y=*e->screen_height-116;
    language(p,0x2c,0xde,15,y,T);
    for(int i=0;i<2;++i) for(int j=0;j<4;++j)
        pharaoh_graphics_draw_raised_rect(c->graphics,15+104*i,y+30+20*j,100,18);
    c->draw_empire_controls();
    pharaoh_graphics_fill_rect(c->graphics,223,*e->screen_height-114,*e->screen_width-238,109,0xf73b);
    pharaoh_graphics_draw_raised_rect(c->graphics,223,*e->screen_height-114,*e->screen_width-238,109);
    c->draw_empire_details();
}
void pharaoh_ui_name_entry_panel(const PharaohWindowExtensionsLive *c)
{
    const PharaohPanelExtensions *p=c->panel;
    pharaoh_panel_frame_draw_native(p->panel,OX+128,OY+160,24,8);
    centered(p,0x1f,0,OX+128,OY+172,384,T,0);
    language(p,0xd,5,OX+395,OY+255,N);
    int selected=*p->focused==1;
    pharaoh_info_layout_draw_border(p->layout,0,OX+352,OY+246,25,25,selected,OX,OY);
    centered(p,0xd,8,OX+145,OY+256,180,N,selected?0xf800:0);
    pharaoh_info_layout_draw_inner_panel(p->layout,OX+160,OY+208,20,2,OX,OY);
    pharaoh_text_cursor_reset(c->text_input);
    pharaoh_bitmap_text_draw_native(font(p,*p->font_white),c->bitmap_text,c->name,OX+176,OY+216,
        *p->font_white,0);
    c->draw_caret(OX+176,OY+217,0xffff);
}
