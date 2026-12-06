#include "pharaoh/ui/relative_draw_wrappers.h"
#include <string.h>

/* 0x004CD1F0 */
void pharaoh_bitmap_draw_relative_selection(const PharaohRelativeDrawBindings *c,int32_t group,int32_t entry,const int16_t rect[2],int32_t font_id,uint16_t color,int32_t dx,int32_t dy)
{
    int32_t y = (int32_t)((uint32_t)rect[1]+(uint32_t)*c->origin_y+(uint32_t)dy);
    int32_t x = (int32_t)((uint32_t)rect[0]+(uint32_t)*c->origin_x+(uint32_t)dx);
    pharaoh_bitmap_text_draw_selection_native(c->font,c->draw_state,c->selection,group,entry,x,y,font_id,color);
}

/* 0x004CD340 */
void pharaoh_bitmap_draw_relative_year(const PharaohRelativeDrawBindings *c,int32_t mode,int32_t year,const int16_t rect[2],int32_t font_id,uint16_t color,int32_t dx,int32_t dy)
{
    int32_t y = (int32_t)((uint32_t)rect[1]+(uint32_t)*c->origin_y+(uint32_t)dy);
    int32_t x = (int32_t)((uint32_t)rect[0]+(uint32_t)*c->origin_x+(uint32_t)dx);
    pharaoh_bitmap_text_draw_year_native(c->font,c->draw_state,c->selection,c->scratch_text,mode,year,x,y,font_id,color);
}

/* 0x004CD390 */
void pharaoh_bitmap_draw_relative_text(const PharaohRelativeDrawBindings *c,const uint8_t *text,const int16_t rect[2],int32_t font_id,uint16_t color,int32_t dx,int32_t dy)
{
    int32_t y = (int32_t)((uint32_t)rect[1]+(uint32_t)*c->origin_y+(uint32_t)dy);
    int32_t x = (int32_t)((uint32_t)rect[0]+(uint32_t)*c->origin_x+(uint32_t)dx);
    const PharaohBitmapFont *font = c->select_font(font_id);
    pharaoh_bitmap_text_draw_native(font,c->draw_state,text,x,y,font_id,color);
}

/* 0x004CD2E0 */
void pharaoh_bitmap_draw_relative_number_centered(const PharaohRelativeDrawBindings *c,int32_t value,char prefix,const char *suffix,const int16_t rect[3],int32_t font_id,uint16_t color,int32_t dx,int32_t dy)
{
    int32_t width = (int32_t)rect[2] - rect[0];
    int32_t y = (int32_t)((uint32_t)rect[1]+(uint32_t)*c->origin_y+(uint32_t)dy);
    int32_t x = (int32_t)((uint32_t)rect[0]+(uint32_t)*c->origin_x+(uint32_t)dx);
    pharaoh_bitmap_text_draw_number_centered_native(c->centered,c->scratch_text,value,prefix,suffix,x,y,width,font_id,color);
}

/* 0x005208C0 */
void pharaoh_city_draw_with_overlay(const PharaohCityRedrawBindings *c)
{
    pharaoh_sidebar_draw_background(c->sidebar,c->sidebar_ops);
    pharaoh_city_render_current_view(c->city);
    if (*c->redraw_request >= 2u) {
        *c->overlay_state = 0;
        c->redraw_overlay();
    }
}

/* 0x00520B60 */
void pharaoh_logo_draw_and_reset_timer(const PharaohLogoRedrawBindings *c)
{
    pharaoh_video_clear_display_buffer(*c->pixels,*c->width,*c->height);
    int32_t y = *c->y, x = *c->x, image = *c->image;
    (void)pharaoh_image_draw(c->drawing,image,x,y);
    *c->timer = 100;
}

/* 0x00536620 */
void pharaoh_network_draw_hint(const PharaohNetworkHintBindings *c)
{
    if (*c->enabled == 0) return;
    int32_t y = (int32_t)((uint32_t)*c->origin_y*2u+0xdcu);
    pharaoh_panel_blocks_draw(c->panel,6,0,y,12,15,1);
    pharaoh_bitmap_text_draw_centered_native(c->text,c->label,0,(int32_t)((uint32_t)y+6u),192,*c->font_id,0xffff);
}
