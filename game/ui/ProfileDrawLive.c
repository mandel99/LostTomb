#include "ui/ProfileDrawLive.h"
#include "core/PercentageAdjust.h"
#include "core/PercentageScale.h"
#define ADD(a,b) ((int32_t)((uint32_t)(a)+(uint32_t)(b)))
#define X(n) ADD(*c->originX,(n))
#define Y(n) ADD(*c->originY,(n))
/* 0x00516720 */
void UiProfileRowsDrawLive(const ProfileDrawLive *c)
{
    for(int32_t i=0;i<12;i++) {
        int32_t index=ADD(*c->first,i);
        if(index<0||index>=*c->count) continue;
        int32_t offset=(*c->offsets)[index];
        /* Native adds two 32-bit cells before checking the resulting pointer. */
        const char *name=(const char *)((uintptr_t)*c->strings+(uintptr_t)(intptr_t)offset);
        if(!name) continue;
        int32_t f=(*c->focused==i+1||index==*c->selected)?*c->fontWhite:*c->fontAlt;
        c->drawNameRect(c->userData,name,(const MenuRect *)(const void *)(c->rowButtons+i*0x1c),f,0,0,0);
    }
    int32_t f=*c->fontNormal; /* native holds this font across all four buttons */
    static const int32_t labels[]={0,1,2,4};
    for(int32_t i=0;i<4;i++) {
        const MenuRect *rect=(const MenuRect *)(const void *)(c->actionButtons+i*0x1c);
        MenuDrawBorderRect(c->menu,1,rect,*c->focused==13+i,0,0);
        MenuDrawCenteredRect(c->menu,0x124,labels[i],rect,f,0,4,7);
    }
}
/* 0x00516630: tail-jumps to 005165C0, recovered directly from EXE. */
void UiProfileScreenDrawLive(const ProfileDrawLive *c)
{
    if(*c->redraw==1) {
        VideoClearDisplayBuffer(*c->screenPixels,*c->screenWidth,*c->screenHeight);
        ImageDraw(c->image,*c->backgroundImage,X(0),Y(0));
    }
    int32_t x=X(0x80),y=Y(0x28);
    *c->uiRedraw=1;
    PanelFrameDrawNative(c->panel,x,y,0x18,0x17);
    InnerPanelFrameDrawNative(c->inner,X(0x90),Y(0x78),0x14,0xd);
    int32_t count=PlayerSelectionImageButtonCount();
    ImageButtonsDraw(X(0),Y(0),c->imageButtons,count,c->buttonState);
    int32_t f=*c->fontTitle;
    BitmapTextCenteredNativeContext draw=*c->catalog->drawing;
    BitmapTextCatalogCenteredNativeContext catalog=*c->catalog;
    draw.font=c->resolveFont(c->userData,f);
    catalog.drawing=&draw;
    BitmapTextDrawCatalogCenteredNative(&catalog,0x124,3,X(0x80),Y(0x3a),0x180,f,0);
    UiProfileRowsDrawLive(c);
    InnerPanelFrameDrawNative(c->inner,X(0x1d3),Y(0x92),2,10);
    count=*c->count;
    int32_t range=ADD(count,-12);
    if(range<=0) return;
    int32_t first=*c->first,percent;
    if(first<=0) percent=0;
    else if(ADD(first,12)>=count) percent=100;
    else percent=ScaleValueToPercent(first,range).value; /* positive range: no IDIV overflow */
    int32_t distance=AdjustByPercentage(0x82,percent);
    ImageDraw(c->image,ADD(*c->scrollbarBase,0x27),X(0x1d8),Y(ADD(0x91,distance)));
}
