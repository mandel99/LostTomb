#include "ui/PanelAndSlider.h"
#include <string.h>

static int32_t Offset(int32_t value,uint32_t amount) { return (int32_t)((uint32_t)value+amount); }
static void Centered(const DialogPanelBindings *c,int32_t group,int32_t entry,int32_t x,int32_t y,int32_t width,const int32_t *font)
{
    int32_t id=*font, ox=*c->originX, oy=*c->originY;
    UiTextDrawCenteredLanguage(c->text,c->font(id),group,entry,x,y,width,id,0,ox,oy);
}

/* 0x00536BA0 */
void UiDrawHorizontalStrip(const StripDrawBindings *c,int32_t x,int32_t y,int32_t count)
{
    int32_t phase=0;
    *c->y=y;
    for (int32_t i=0;i<count;++i) {
        int32_t px=Offset(x,(uint32_t)i*16u);
        *c->x=px;
        int32_t image;
        if (i==0) image=Offset(*c->base,0x2a);
        else if (i>=count-1) image=Offset(*c->base,0x30);
        else { image=Offset(*c->base,0x2bu+(uint32_t)phase); ++phase; }
        *c->image=image;
        (void)ImageDraw(c->drawing,image,px,*c->y);
        if (phase>=5) phase=0;
    }
}

/* 0x004C72B0 */
void UiDrawSliderThumb(const SliderDrawBindings *c)
{
    int32_t max=*c->maximum;
    if (max<=0) return;
    int32_t value=*c->value;
    int32_t pct=value<=0?0:value>=max?100:ScaleValueToPercent(value,max).value;
    int32_t dy=AdjustByPercentage((int32_t)((uint32_t)*c->heightBlocks*16u-0x4du),pct);
    if (*c->overrideEnabled) dy=*c->overrideOffset;
    int32_t y=Offset(*c->originY,(uint32_t)dy+0x1au);
    int32_t x=Offset(*c->originX,(uint32_t)*c->widthBlocks*16u+6u);
    (void)ImageDraw(c->drawing,Offset(*c->base,0x27),x,y);
}

/* 0x005344C0 */
void UiDrawDialogHeader(const DialogPanelBindings *c,int32_t entry)
{
    int32_t x=Offset(*c->originX,0x10), y=Offset(*c->originY,0x20);
    PanelFrameDrawNative(c->panel,x,y,0x23,4);
    Centered(c,0x13,Offset(entry,UINT32_MAX-1u),Offset(x,3),Offset(y,0x10),0x230,c->titleFont);
    Centered(c,0xd,1,x,Offset(y,0x24),0x230,c->bodyFont);
}

/* 0x00534540 */
void UiDrawMessage92(const DialogPanelBindings *c)
{
    int32_t x=Offset(*c->originX,0x50),y=Offset(*c->originY,0x40);
    VideoClearDisplayBuffer(*c->pixels,*c->width,*c->height);
    PanelFrameDrawNative(c->panel,x,y,0x1e,10);
    int32_t id=*c->bodyFont,ox=*c->originX,oy=*c->originY;
    InfoUiDrawMultiline(c->layout,c->wrapped,c->font(id),0x92,0,Offset(x,0x20),Offset(y,0x1e),0x1a0,id,0,ox,oy);
}

/* 0x005345A0 */
void UiDrawDialogOption(const DialogPanelBindings *c)
{
    int32_t ox=*c->originX,oy=*c->originY;
    int32_t x=Offset(ox,0xf0),y=Offset(oy,0xb0);
    InfoLayoutDrawBorder(c->layout,0,x,y,0xa0,0x20,*c->selected==1,ox,oy);
    Centered(c,0x12,3,x,Offset(y,0xb),0xa0,c->bodyFont);
}

