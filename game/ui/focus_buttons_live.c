#include "pharaoh/ui/focus_buttons_live.h"
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
/* 0x005271F0 */
void pharaoh_ui_two_button_focus_refresh(const PharaohLiveTwoButtonFocus *c)
{
    int32_t focus=*c->focus;
    if (focus==*c->previous_focus || focus<0 || focus>2) return;
    *c->previous_focus=focus;
    pharaoh_info_layout_draw_border(c->layout,0,add(*c->panel_x,0x1f5),add(*c->panel_y,0x3c),0x6a,0x39,focus==1,*c->origin_x,*c->origin_y);
    pharaoh_info_layout_draw_border(c->layout,0,add(*c->panel_x,0x1f5),add(*c->panel_y,0xa0),0x6a,0x39,focus==2,*c->origin_x,*c->origin_y);
}
static void action_button(const PharaohLiveActionButtons *c,uint8_t bit,int32_t label,int32_t focus,const PharaohMenuRect *rect)
{
    if (!(*c->enabled_mask & bit)) return;
    const PharaohLiveActionPosition *p=&c->positions[*c->selected_position];
    pharaoh_menu_draw_centered_rect(c->renderer,0x2c,label,rect,*c->font,0,p->x+4,p->y+4);
    p=&c->positions[*c->selected_position];
    pharaoh_menu_draw_border_rect(c->renderer,1,rect,*c->focus==focus,p->x,p->y);
}
/* 0x004C5CE0: masks and positions are re-read after drawing calls. */
void pharaoh_ui_action_buttons_draw(const PharaohLiveActionButtons *c)
{
    action_button(c,4,0xcf,3,c->rect3);
    action_button(c,1,0xd0,1,c->rect1);
    action_button(c,2,0xd1,2,c->rect2);
}
