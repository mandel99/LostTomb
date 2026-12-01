#include "pharaoh/ui/scroll_marker_live.h"
#include "pharaoh/core/percentage_scale.h"
#include "pharaoh/core/percentage_adjust.h"
static int32_t add32(int32_t a,int32_t b) { return (int32_t)((uint32_t)a+(uint32_t)b); }
/* 0x00532830 */
void pharaoh_ui_draw_scroll_marker_live(const PharaohScrollMarkerLive *c)
{
    const int32_t mode=*c->mode,total=*c->total;
    const int32_t visible=mode==0?12:15;
    const int32_t range=add32(total,-visible);
    if (range<=0) return;
    const int32_t position=*c->position;
    int32_t percentage;
    if (position<=0) percentage=0;
    else if (add32(position,visible)>=total) percentage=100;
    /* range is positive, so signed division overflow is impossible. */
    else percentage=pharaoh_scale_value_to_percent(position,range).value;
    const int32_t delta=pharaoh_adjust_by_percentage(mode==0?130:164,percentage);
    const int32_t x=add32(*c->origin_x,mode==0?472:284);
    const int32_t y=add32(add32(*c->origin_y,delta),mode==0?145:245);
    (void)pharaoh_image_draw(c->drawing,add32(*c->image_base,39),x,y);
}
