#include "ui/WarningScrollLive.h"
#include "core/PercentageAdjust.h"
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
uint32_t WarningScrollDragLive(const WarningScrollLive *c){
    if(*c->count<=0||!*c->mouseActive)return 0;
    int32_t x=Add((int32_t)((uint32_t)*c->widthBlocks*16u),*c->x);
    int32_t h=Add((int32_t)((uint32_t)*c->heightBlocks*16u),-52);
    int32_t mx=*c->mouseX;
    if(mx<Add(x,1)||mx>Add(x,41))return 0;
    int32_t y=*c->y,my=*c->mouseY;
    if(my<Add(y,26)||my>Add(Add(y,h),26))return 0;
    int32_t off=(int32_t)((uint32_t)my-(uint32_t)y-11u);
    if(off>h)off=h;
    PercentageScaleResult p=ScaleValueToPercent(off,h);
    if(p.status!=PercentageScaleValue){c->divideFault();return 0;}
    *c->scroll=AdjustByPercentage(*c->count,p.value);
    *c->dragging=1;*c->thumb=Add(off,-25);
    if(*c->thumb<0)*c->thumb=0;
    *c->redraw=1;return 1;
}
