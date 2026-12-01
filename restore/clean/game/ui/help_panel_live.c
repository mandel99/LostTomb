#include "pharaoh/ui/help_panel_live.h"
static int32_t add(int32_t x,uint32_t n){return (int32_t)((uint32_t)x+n);}
/* 0x00538850 */
void pharaoh_help_panel_draw_live(const PharaohHelpPanelLive *c)
{
    int32_t entry=add(*c->button_parameter,0x20);
    if (entry<0) return;
    pharaoh_unit_panel_grey_rect(c->unit_panel,add(*c->panel_x,0x20),add(*c->panel_y,0x3c),0x240,0x110,0);
    pharaoh_panel_frame_draw_native(c->frame,add(*c->panel_x,0x10),add(*c->panel_y,0x90),0x26,0xd);
    pharaoh_info_ui_draw_multiline(c->layout,c->wrapped,c->font,0x3b,entry,add(*c->panel_x,0x20),add(*c->panel_y,0xa0),0x264,*c->font_id,0,*c->origin_x,*c->origin_y);
    pharaoh_ui_text_draw_centered_language(c->text,c->font,0xd,1,add(*c->panel_x,0x10),add(*c->panel_y,0x148),0x260,*c->font_id,0,*c->origin_x,*c->origin_y);
}
