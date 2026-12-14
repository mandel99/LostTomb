#include "ui/RelativeDrawWrappers.h"
#include <string.h>

/* 0x004CD1F0 */
void BitmapDrawRelativeSelection(const RelativeDrawBindings *c,int32_t group,int32_t entry,const int16_t rect[2],int32_t fontId,uint16_t color,int32_t dx,int32_t dy)
{
    int32_t y = (int32_t)((uint32_t)rect[1]+(uint32_t)*c->originY+(uint32_t)dy);
    int32_t x = (int32_t)((uint32_t)rect[0]+(uint32_t)*c->originX+(uint32_t)dx);
    BitmapTextDrawSelectionNative(c->font,c->drawState,c->selection,group,entry,x,y,fontId,color);
}

/* 0x004CD340 */
void BitmapDrawRelativeYear(const RelativeDrawBindings *c,int32_t mode,int32_t year,const int16_t rect[2],int32_t fontId,uint16_t color,int32_t dx,int32_t dy)
{
    int32_t y = (int32_t)((uint32_t)rect[1]+(uint32_t)*c->originY+(uint32_t)dy);
    int32_t x = (int32_t)((uint32_t)rect[0]+(uint32_t)*c->originX+(uint32_t)dx);
    BitmapTextDrawYearNative(c->font,c->drawState,c->selection,c->scratchText,mode,year,x,y,fontId,color);
}

/* 0x004CD390 */
void BitmapDrawRelativeText(const RelativeDrawBindings *c,const uint8_t *text,const int16_t rect[2],int32_t fontId,uint16_t color,int32_t dx,int32_t dy)
{
    int32_t y = (int32_t)((uint32_t)rect[1]+(uint32_t)*c->originY+(uint32_t)dy);
    int32_t x = (int32_t)((uint32_t)rect[0]+(uint32_t)*c->originX+(uint32_t)dx);
    const BitmapFont *font = c->selectFont(fontId);
    BitmapTextDrawNative(font,c->drawState,text,x,y,fontId,color);
}

/* 0x004CD2E0 */
void BitmapDrawRelativeNumberCentered(const RelativeDrawBindings *c,int32_t value,char prefix,const char *suffix,const int16_t rect[3],int32_t fontId,uint16_t color,int32_t dx,int32_t dy)
{
    int32_t width = (int32_t)rect[2] - rect[0];
    int32_t y = (int32_t)((uint32_t)rect[1]+(uint32_t)*c->originY+(uint32_t)dy);
    int32_t x = (int32_t)((uint32_t)rect[0]+(uint32_t)*c->originX+(uint32_t)dx);
    BitmapTextDrawNumberCenteredNative(c->centered,c->scratchText,value,prefix,suffix,x,y,width,fontId,color);
}

/* 0x005208C0 */
void CityDrawWithOverlay(const CityRedrawBindings *c)
{
    SidebarDrawBackground(c->sidebar,c->sidebarOps);
    CityRenderCurrentView(c->city);
    if (*c->redrawRequest >= 2u) {
        *c->overlayState = 0;
        c->redrawOverlay();
    }
}

/* 0x00520B60 */
void LogoDrawAndResetTimer(const LogoRedrawBindings *c)
{
    VideoClearDisplayBuffer(*c->pixels,*c->width,*c->height);
    int32_t y = *c->y, x = *c->x, image = *c->image;
    (void)ImageDraw(c->drawing,image,x,y);
    *c->timer = 100;
}

/* 0x00536620 */
void NetworkDrawHint(const NetworkHintBindings *c)
{
    if (*c->enabled == 0) return;
    int32_t y = (int32_t)((uint32_t)*c->originY*2u+0xdcu);
    PanelBlocksDraw(c->panel,6,0,y,12,15,1);
    BitmapTextDrawCenteredNative(c->text,c->label,0,(int32_t)((uint32_t)y+6u),192,*c->fontId,0xffff);
}
