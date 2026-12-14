#include "ui/EventListScroll.h"

#include "core/PercentageAdjust.h"
#include "core/PercentageScale.h"

/* Complete PascalCase C migrations of 0x004483F0 and 0x004484B0. */
uint32_t EventListDragScrollbar(EventListScrollContext *c)
{
    int32_t extra,position,percentage,value;
    if(c->eventCount<=12&&c->scrollPosition==0)return 0;
    if(c->mouseLeftDown==0u)return 0;
    if(c->mouseX<c->panelX+508||c->mouseX>c->panelX+540)return 0;
    if(c->mouseY<c->panelY+80||c->mouseY>c->panelY+300)return 0;
    extra=c->eventCount-12;if(extra<0)extra=0;
    position=c->mouseY-c->panelY-80;if(position>196)position=196;
    percentage=ScaleValueToPercent(position,196).value;
    value=AdjustByPercentage(extra,percentage);
    if(value>=0&&value<c->eventCount)c->scrollPosition=value;
    *c->redrawRequested=2;return 1;
}

void EventListDrawScrollDot(const EventListScrollContext *c)
{
    int32_t extra=c->eventCount-12,percentage,offset;
    if(extra<1){if(c->scrollPosition==0)return;percentage=100;}
    else{
        percentage=ScaleValueToPercent(c->scrollPosition,extra).value;
        if(percentage>=101)percentage=100;
    }
    offset=AdjustByPercentage(196,percentage);
    c->drawImage(c->userData,c->scrollbarImageBase+39,c->panelX+516,c->panelY+80+offset);
}
