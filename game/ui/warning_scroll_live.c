#include "pharaoh/ui/warning_scroll_live.h"
#include "pharaoh/core/percentage_adjust.h"
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
uint32_t pharaoh_warning_scroll_drag_live(const PharaohWarningScrollLive *c){
    if(*c->count<=0||!*c->mouse_active)return 0;
    int32_t x=add((int32_t)((uint32_t)*c->width_blocks*16u),*c->x);
    int32_t h=add((int32_t)((uint32_t)*c->height_blocks*16u),-52);
    int32_t mx=*c->mouse_x;
    if(mx<add(x,1)||mx>add(x,41))return 0;
    int32_t y=*c->y,my=*c->mouse_y;
    if(my<add(y,26)||my>add(add(y,h),26))return 0;
    int32_t off=(int32_t)((uint32_t)my-(uint32_t)y-11u);
    if(off>h)off=h;
    PharaohPercentageScaleResult p=pharaoh_scale_value_to_percent(off,h);
    if(p.status!=PHARAOH_PERCENTAGE_SCALE_VALUE){c->divide_fault();return 0;}
    *c->scroll=pharaoh_adjust_by_percentage(*c->count,p.value);
    *c->dragging=1;*c->thumb=add(off,-25);
    if(*c->thumb<0)*c->thumb=0;
    *c->redraw=1;return 1;
}
