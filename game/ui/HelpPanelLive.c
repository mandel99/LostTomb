#include "ui/HelpPanelLive.h"
static int32_t Add(int32_t x,uint32_t n){return (int32_t)((uint32_t)x+n);}
/* 0x00538850 */
void HelpPanelDrawLive(const HelpPanelLive *c)
{
    int32_t entry=Add(*c->buttonParameter,0x20);
    if (entry<0) return;
    UnitPanelGreyRect(c->unitPanel,Add(*c->panelX,0x20),Add(*c->panelY,0x3c),0x240,0x110,0);
    PanelFrameDrawNative(c->frame,Add(*c->panelX,0x10),Add(*c->panelY,0x90),0x26,0xd);
    InfoUiDrawMultiline(c->layout,c->wrapped,c->font,0x3b,entry,Add(*c->panelX,0x20),Add(*c->panelY,0xa0),0x264,*c->fontId,0,*c->originX,*c->originY);
    UiTextDrawCenteredLanguage(c->text,c->font,0xd,1,Add(*c->panelX,0x10),Add(*c->panelY,0x148),0x260,*c->fontId,0,*c->originX,*c->originY);
}
