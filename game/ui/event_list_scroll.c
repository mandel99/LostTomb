#include "pharaoh/ui/event_list_scroll.h"

#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/core/percentage_scale.h"

/* Complete PascalCase C migrations of 0x004483F0 and 0x004484B0. */
uint32_t pharaoh_event_list_drag_scrollbar(PharaohEventListScrollContext *c)
{
    int32_t extra,position,percentage,value;
    if(c->event_count<=12&&c->scroll_position==0)return 0;
    if(c->mouse_left_down==0u)return 0;
    if(c->mouse_x<c->panel_x+508||c->mouse_x>c->panel_x+540)return 0;
    if(c->mouse_y<c->panel_y+80||c->mouse_y>c->panel_y+300)return 0;
    extra=c->event_count-12;if(extra<0)extra=0;
    position=c->mouse_y-c->panel_y-80;if(position>196)position=196;
    percentage=pharaoh_scale_value_to_percent(position,196).value;
    value=pharaoh_adjust_by_percentage(extra,percentage);
    if(value>=0&&value<c->event_count)c->scroll_position=value;
    *c->redraw_requested=2;return 1;
}

void pharaoh_event_list_draw_scroll_dot(const PharaohEventListScrollContext *c)
{
    int32_t extra=c->event_count-12,percentage,offset;
    if(extra<1){if(c->scroll_position==0)return;percentage=100;}
    else{
        percentage=pharaoh_scale_value_to_percent(c->scroll_position,extra).value;
        if(percentage>=101)percentage=100;
    }
    offset=pharaoh_adjust_by_percentage(196,percentage);
    c->draw_image(c->user_data,c->scrollbar_image_base+39,c->panel_x+516,c->panel_y+80+offset);
}
