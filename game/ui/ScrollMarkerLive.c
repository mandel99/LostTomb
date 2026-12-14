#include "ui/ScrollMarkerLive.h"
#include "core/PercentageScale.h"
#include "core/PercentageAdjust.h"
static int32_t Add32(int32_t a,int32_t b) { return (int32_t)((uint32_t)a+(uint32_t)b); }
/* 0x00532830 */
void UiDrawScrollMarkerLive(const ScrollMarkerLive *c)
{
    const int32_t mode=*c->mode,total=*c->total;
    const int32_t visible=mode==0?12:15;
    const int32_t range=Add32(total,-visible);
    if (range<=0) return;
    const int32_t position=*c->position;
    int32_t percentage;
    if (position<=0) percentage=0;
    else if (Add32(position,visible)>=total) percentage=100;
    /* range is positive, so signed division overflow is impossible. */
    else percentage=ScaleValueToPercent(position,range).value;
    const int32_t delta=AdjustByPercentage(mode==0?130:164,percentage);
    const int32_t x=Add32(*c->originX,mode==0?472:284);
    const int32_t y=Add32(Add32(*c->originY,delta),mode==0?145:245);
    (void)ImageDraw(c->drawing,Add32(*c->imageBase,39),x,y);
}
