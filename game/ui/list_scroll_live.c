#include "pharaoh/ui/list_scroll_live.h"
#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/core/percentage_scale.h"
#include <string.h>
static int32_t add(int32_t a,int32_t b) { return (int32_t)((uint32_t)a+(uint32_t)b); }
static int32_t sub(int32_t a,int32_t b) { return (int32_t)((uint32_t)a-(uint32_t)b); }
static int32_t scroll_value(const PharaohPlayerListScroll *c)
{
    int32_t value;
    memcpy(&value,c->players[*c->current_player].bytes+0x4834,4);
    return value;
}
static int32_t click_value(const PharaohListScrollInput *c,int32_t visible,int32_t left,int32_t right,int32_t top,int32_t bottom,int32_t travel,int32_t *value)
{
    int32_t count=*c->count;
    if(count<=visible || !*c->mouse_active) return 0;
    int32_t x=*c->mouse_x, ox=*c->origin_x;
    if(x<add(ox,left) || x>add(ox,right)) return 0;
    int32_t oy=*c->origin_y,y=*c->mouse_y;
    if(y<add(oy,top) || y>add(oy,bottom)) return 0;
    int32_t pos=sub(sub(y,oy),top);
    if(pos>travel) pos=travel;
    *value=pharaoh_adjust_by_percentage(sub(count,visible),pharaoh_scale_value_to_percent(pos,travel).value);
    return 1;
}
/* 0x0055BB90 */
uint32_t pharaoh_ui_player_list_scroll_click(const PharaohPlayerListScroll *c)
{
    int32_t value;
    if(!click_value(&c->input,15,0x250,0x26c,0x4e,0x16e,0x100,&value)) return 0;
    int32_t player=*c->current_player;
    value=add(value,1);
    *c->input.redraw=2;
    memcpy(c->players[player].bytes+0x4834,&value,4);
    return 1;
}
/* 0x0055A060 */
void pharaoh_ui_player_list_scroll_draw(const PharaohPlayerListScroll *c)
{
    int32_t count=*c->input.count,extra=sub(count,15);
    if(extra<=0) return;
    int32_t value=scroll_value(c),pct;
    if(value<=1) pct=0;
    else if(add(value,14)>count) pct=100;
    else pct=pharaoh_scale_value_to_percent(sub(value,1),extra).value;
    int32_t dy=pharaoh_adjust_by_percentage(256,pct);
    int32_t y=add(add(*c->input.origin_y,dy),0x4e);
    int32_t x=add(*c->input.origin_x,0x255);
    int32_t image=add(*c->image_base,0x27);
    (void)pharaoh_image_draw(c->drawing,image,x,y);
}
/* 0x005168E0 */
uint32_t pharaoh_ui_profile_list_scroll_click(const PharaohListScrollInput *c,int32_t *scroll)
{
    int32_t value;
    if(!click_value(c,12,0x1d0,0x1f0,0x91,0x12c,0x82,&value)) return 0;
    *scroll=value;
    *c->redraw=2;
    return 1;
}
