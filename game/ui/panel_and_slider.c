#include "pharaoh/ui/panel_and_slider.h"
#include <string.h>

static int32_t offset(int32_t value,uint32_t amount) { return (int32_t)((uint32_t)value+amount); }
static void centered(const PharaohDialogPanelBindings *c,int32_t group,int32_t entry,int32_t x,int32_t y,int32_t width,const int32_t *font)
{
    int32_t id=*font, ox=*c->origin_x, oy=*c->origin_y;
    pharaoh_ui_text_draw_centered_language(c->text,c->font(id),group,entry,x,y,width,id,0,ox,oy);
}

/* 0x00536BA0 */
void pharaoh_ui_draw_horizontal_strip(const PharaohStripDrawBindings *c,int32_t x,int32_t y,int32_t count)
{
    int32_t phase=0;
    *c->y=y;
    for (int32_t i=0;i<count;++i) {
        int32_t px=offset(x,(uint32_t)i*16u);
        *c->x=px;
        int32_t image;
        if (i==0) image=offset(*c->base,0x2a);
        else if (i>=count-1) image=offset(*c->base,0x30);
        else { image=offset(*c->base,0x2bu+(uint32_t)phase); ++phase; }
        *c->image=image;
        (void)pharaoh_image_draw(c->drawing,image,px,*c->y);
        if (phase>=5) phase=0;
    }
}

/* 0x004C72B0 */
void pharaoh_ui_draw_slider_thumb(const PharaohSliderDrawBindings *c)
{
    int32_t max=*c->maximum;
    if (max<=0) return;
    int32_t value=*c->value;
    int32_t pct=value<=0?0:value>=max?100:pharaoh_scale_value_to_percent(value,max).value;
    int32_t dy=pharaoh_adjust_by_percentage((int32_t)((uint32_t)*c->height_blocks*16u-0x4du),pct);
    if (*c->override_enabled) dy=*c->override_offset;
    int32_t y=offset(*c->origin_y,(uint32_t)dy+0x1au);
    int32_t x=offset(*c->origin_x,(uint32_t)*c->width_blocks*16u+6u);
    (void)pharaoh_image_draw(c->drawing,offset(*c->base,0x27),x,y);
}

/* 0x005344C0 */
void pharaoh_ui_draw_dialog_header(const PharaohDialogPanelBindings *c,int32_t entry)
{
    int32_t x=offset(*c->origin_x,0x10), y=offset(*c->origin_y,0x20);
    pharaoh_panel_frame_draw_native(c->panel,x,y,0x23,4);
    centered(c,0x13,offset(entry,UINT32_MAX-1u),offset(x,3),offset(y,0x10),0x230,c->title_font);
    centered(c,0xd,1,x,offset(y,0x24),0x230,c->body_font);
}

/* 0x00534540 */
void pharaoh_ui_draw_message_92(const PharaohDialogPanelBindings *c)
{
    int32_t x=offset(*c->origin_x,0x50),y=offset(*c->origin_y,0x40);
    pharaoh_video_clear_display_buffer(*c->pixels,*c->width,*c->height);
    pharaoh_panel_frame_draw_native(c->panel,x,y,0x1e,10);
    int32_t id=*c->body_font,ox=*c->origin_x,oy=*c->origin_y;
    pharaoh_info_ui_draw_multiline(c->layout,c->wrapped,c->font(id),0x92,0,offset(x,0x20),offset(y,0x1e),0x1a0,id,0,ox,oy);
}

/* 0x005345A0 */
void pharaoh_ui_draw_dialog_option(const PharaohDialogPanelBindings *c)
{
    int32_t ox=*c->origin_x,oy=*c->origin_y;
    int32_t x=offset(ox,0xf0),y=offset(oy,0xb0);
    pharaoh_info_layout_draw_border(c->layout,0,x,y,0xa0,0x20,*c->selected==1,ox,oy);
    centered(c,0x12,3,x,offset(y,0xb),0xa0,c->body_font);
}

