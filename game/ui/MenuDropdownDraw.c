#include "ui/MenuDropdownDraw.h"
#include "ui/WindowIds.h"
#include "core/StaticObjects.h"

static int16_t Word(uint32_t bits)
{
    const uint16_t low=(uint16_t)bits;
    return low<=INT16_MAX?(int16_t)low:(int16_t)((int32_t)low-65536);
}
static int32_t Add(int32_t a,int32_t b)
{
    const uint32_t bits=(uint32_t)a+(uint32_t)b;
    return bits<=INT32_MAX?(int32_t)bits:
        (int32_t)((int64_t)bits-INT64_C(0x100000000));
}

/* Complete old mixed Unit00397 algorithm with explicit observed cells. */
void MenuDropdownDraw(const MenuDropdownDrawContext *c)
{
    if(*c->menu->currentWindow!=WindowCityTopMenu || *c->menu->selectedHeader==0) return;
    const MenuBarFocusRecord *const header=*c->menu->activeHeader;
    *c->currentItem=*c->headerItems;
    const int16_t count=*c->headerCount;
    const int32_t x=header->left,y=header->top,group=header->reserved06;
    *c->scratchHeight=Word((uint32_t)(int32_t)count*20u+20u);
    *c->scratchWidth=10;
    const int16_t width=Word((uint32_t)NativeMetricSelect004d5ef0(
        group,c->menuWidths));
    *c->scratchWidth=width;
    PanelPatternFillNative(c->panel,x,Add(y,18),width,
        (int32_t)*c->scratchHeight/16);
    for(int32_t index=1;index<=count;++index) {
        const int32_t rowY=Add(Add((*c->currentItem)->relativeY,y),30);
        const int32_t entry=(*c->currentItem)->textEntry;
        if((uint32_t)index==*c->menu->hoveredItem) {
            *c->drawing->outline=1;
            *c->scratchHeight=16;
            *c->scratchWidth=width;
            BitmapTextDrawSelectionNative(c->highlightFont,c->drawing,
                c->selection,group,entry,Add(x,8),rowY,
                (int32_t)c->highlightFont->firstImage,0xfac1);
            *c->drawing->outline=0;
        } else BitmapTextDrawSelectionNative(c->normalFont,c->drawing,
            c->selection,group,entry,Add(x,8),rowY,
            (int32_t)c->normalFont->firstImage,0);
        ++*c->currentItem;
    }
}
