#include "pharaoh/ui/menu_panels_live.h"
static int32_t add(int32_t x,int32_t y){return (int32_t)((uint32_t)x+(uint32_t)y);}
/* 0x00537940 */
void MonumentsOverseerBurialGoodsDrawBackground(const PharaohBurialGoodsPanel *c)
{
    const PharaohLiveMenuPanels *u=&c->ui;
    int32_t resource=c->players[*c->current_player].burial_resource;
    pharaoh_panel_frame_draw_native(u->frame,add(*c->panel_x,96),add(*c->panel_y,144),30,15);
    (void)pharaoh_image_draw(c->drawing,add(*c->resource_image_base,resource),add(*c->panel_x,128),add(*c->panel_y,160));
    pharaoh_ui_text_draw_centered_language(u->text,u->title_font_view,199,10,add(*c->panel_x,128),add(*c->panel_y,160),432,*u->title_font,0,*u->origin_x,*u->origin_y);
    pharaoh_info_layout_draw_inner_panel(u->layout,add(*c->panel_x,112),add(*c->panel_y,208),28,5,*u->origin_x,*u->origin_y);
    pharaoh_ui_text_draw_centered_language(u->text,u->normal_font_view,13,4,add(*c->panel_x,400),add(*c->panel_y,341),160,*u->normal_font,0,*u->origin_x,*u->origin_y);
}
/* 0x00520D00 */
void pharaoh_ui_menu_list_draw(const PharaohLiveMenuList *c)
{
    const PharaohLiveMenuPanels *u=&c->ui;
    int32_t x=302,y=174;
    switch(*c->display_mode){case 1:x=110;y=30;break;case 2:x=190;y=90;break;default:break;}
    pharaoh_panel_frame_draw_native(u->frame,x,y,26,28);
    for(int32_t i=0;i<42;++i){
        int32_t font;
        if(i==0 || i==21)font=*u->normal_font;
        else if(i+1==*c->focused)font=*c->focused_font;
        else if(i==*c->selected)font=*c->selected_font;
        else font=*u->normal_font;
        pharaoh_text_draw_language_rect(c->labels,197,i,c->buttons[i].rect,font,0,115,30,*u->origin_x,*u->origin_y);
    }
    pharaoh_menu_draw_border_rect(c->menu,0,&c->buttons[42].bounds,*c->focused==43,110,30);
    pharaoh_ui_text_draw_centered_in_rect(u->text,u->normal_font_view,18,3,c->buttons[42].rect,*u->normal_font,0,114,34,*u->origin_x,*u->origin_y);
}
static void route_line(const PharaohLiveMenuPanels *c,int32_t entry,int32_t dy)
{
    pharaoh_info_ui_draw_multiline(c->layout,c->wrapped,c->normal_font_view,142,entry,add(*c->origin_x,112),add(*c->origin_y,dy),416,*c->normal_font,0,*c->origin_x,*c->origin_y);
}
/* 0x00525B90 */
void pharaoh_ui_trade_route_panel_draw(const PharaohLiveMenuPanels *c,const PharaohEmpireCityRecord *cities,const int32_t *city_index)
{
    pharaoh_panel_frame_draw_native(c->frame,add(*c->origin_x,80),add(*c->origin_y,64),30,14);
    pharaoh_ui_text_draw_centered_language(c->text,c->title_font_view,142,0,add(*c->origin_x,80),add(*c->origin_y,80),480,*c->title_font,0,*c->origin_x,*c->origin_y);
    if(cities[*city_index].is_sea_trade){route_line(c,1,120);route_line(c,3,184);}else route_line(c,1,152);
    pharaoh_ui_text_draw_language(c->text,c->normal_font_view,142,2,add(*c->origin_x,128),add(*c->origin_y,256),*c->normal_font,0,*c->origin_x,*c->origin_y);
}
