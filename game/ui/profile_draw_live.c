#include "pharaoh/ui/profile_draw_live.h"
#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/core/percentage_scale.h"
#define ADD(a,b) ((int32_t)((uint32_t)(a)+(uint32_t)(b)))
#define X(n) ADD(*c->origin_x,(n))
#define Y(n) ADD(*c->origin_y,(n))
/* 0x00516720 */
void pharaoh_ui_profile_rows_draw_live(const PharaohProfileDrawLive *c)
{
    for(int32_t i=0;i<12;i++) {
        int32_t index=ADD(*c->first,i);
        if(index<0||index>=*c->count) continue;
        int32_t offset=(*c->offsets)[index];
        /* Native adds two 32-bit cells before checking the resulting pointer. */
        const char *name=(const char *)((uintptr_t)*c->strings+(uintptr_t)(intptr_t)offset);
        if(!name) continue;
        int32_t f=(*c->focused==i+1||index==*c->selected)?*c->font_white:*c->font_alt;
        c->draw_name_rect(c->user_data,name,(const PharaohMenuRect *)(const void *)(c->row_buttons+i*0x1c),f,0,0,0);
    }
    int32_t f=*c->font_normal; /* native holds this font across all four buttons */
    static const int32_t labels[]={0,1,2,4};
    for(int32_t i=0;i<4;i++) {
        const PharaohMenuRect *rect=(const PharaohMenuRect *)(const void *)(c->action_buttons+i*0x1c);
        pharaoh_menu_draw_border_rect(c->menu,1,rect,*c->focused==13+i,0,0);
        pharaoh_menu_draw_centered_rect(c->menu,0x124,labels[i],rect,f,0,4,7);
    }
}
/* 0x00516630: tail-jumps to 005165C0, recovered directly from EXE. */
void pharaoh_ui_profile_screen_draw_live(const PharaohProfileDrawLive *c)
{
    if(*c->redraw==1) {
        pharaoh_video_clear_display_buffer(*c->screen_pixels,*c->screen_width,*c->screen_height);
        pharaoh_image_draw(c->image,*c->background_image,X(0),Y(0));
    }
    int32_t x=X(0x80),y=Y(0x28);
    *c->ui_redraw=1;
    pharaoh_panel_frame_draw_native(c->panel,x,y,0x18,0x17);
    pharaoh_inner_panel_frame_draw_native(c->inner,X(0x90),Y(0x78),0x14,0xd);
    int32_t count=pharaoh_player_selection_image_button_count();
    pharaoh_image_buttons_draw(X(0),Y(0),c->image_buttons,count,c->button_state);
    int32_t f=*c->font_title;
    PharaohBitmapTextCenteredNativeContext draw=*c->catalog->drawing;
    PharaohBitmapTextCatalogCenteredNativeContext catalog=*c->catalog;
    draw.font=c->resolve_font(c->user_data,f);
    catalog.drawing=&draw;
    pharaoh_bitmap_text_draw_catalog_centered_native(&catalog,0x124,3,X(0x80),Y(0x3a),0x180,f,0);
    pharaoh_ui_profile_rows_draw_live(c);
    pharaoh_inner_panel_frame_draw_native(c->inner,X(0x1d3),Y(0x92),2,10);
    count=*c->count;
    int32_t range=ADD(count,-12);
    if(range<=0) return;
    int32_t first=*c->first,percent;
    if(first<=0) percent=0;
    else if(ADD(first,12)>=count) percent=100;
    else percent=pharaoh_scale_value_to_percent(first,range).value; /* positive range: no IDIV overflow */
    int32_t distance=pharaoh_adjust_by_percentage(0x82,percent);
    pharaoh_image_draw(c->image,ADD(*c->scrollbar_base,0x27),X(0x1d8),Y(ADD(0x91,distance)));
}
