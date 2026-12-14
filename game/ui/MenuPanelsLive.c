#include "ui/MenuPanelsLive.h"
static int32_t Add(int32_t x,int32_t y){return (int32_t)((uint32_t)x+(uint32_t)y);}
/* 0x00520D00 */
void UiMenuListDraw(const LiveMenuList *c)
{
    const LiveMenuPanels *u=&c->ui;
    int32_t x=302,y=174;
    switch(*c->displayMode){case 1:x=110;y=30;break;case 2:x=190;y=90;break;default:break;}
    PanelFrameDrawNative(u->frame,x,y,26,28);
    for(int32_t i=0;i<42;++i){
        int32_t font;
        if(i==0 || i==21)font=*u->normalFont;
        else if(i+1==*c->focused)font=*c->focusedFont;
        else if(i==*c->selected)font=*c->selectedFont;
        else font=*u->normalFont;
        TextDrawLanguageRect(c->labels,197,i,c->buttons[i].rect,font,0,115,30,*u->originX,*u->originY);
    }
    MenuDrawBorderRect(c->menu,0,&c->buttons[42].bounds,*c->focused==43,110,30);
    UiTextDrawCenteredInRect(u->text,u->normalFontView,18,3,c->buttons[42].rect,*u->normalFont,0,114,34,*u->originX,*u->originY);
}
static void RouteLine(const LiveMenuPanels *c,int32_t entry,int32_t dy)
{
    InfoUiDrawMultiline(c->layout,c->wrapped,c->normalFontView,142,entry,Add(*c->originX,112),Add(*c->originY,dy),416,*c->normalFont,0,*c->originX,*c->originY);
}
/* 0x00525B90 */
void UiTradeRoutePanelDraw(const LiveMenuPanels *c,const EmpireCityRecord *cities,const int32_t *cityIndex)
{
    PanelFrameDrawNative(c->frame,Add(*c->originX,80),Add(*c->originY,64),30,14);
    UiTextDrawCenteredLanguage(c->text,c->titleFontView,142,0,Add(*c->originX,80),Add(*c->originY,80),480,*c->titleFont,0,*c->originX,*c->originY);
    if(cities[*cityIndex].isSeaTrade){RouteLine(c,1,120);RouteLine(c,3,184);}else RouteLine(c,1,152);
    UiTextDrawLanguage(c->text,c->normalFontView,142,2,Add(*c->originX,128),Add(*c->originY,256),*c->normalFont,0,*c->originX,*c->originY);
}
