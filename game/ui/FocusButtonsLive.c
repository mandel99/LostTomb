#include "ui/FocusButtonsLive.h"
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
/* 0x005271F0 */
void UiTwoButtonFocusRefresh(const LiveTwoButtonFocus *c)
{
    int32_t focus=*c->focus;
    if (focus==*c->previousFocus || focus<0 || focus>2) return;
    *c->previousFocus=focus;
    InfoLayoutDrawBorder(c->layout,0,Add(*c->panelX,0x1f5),Add(*c->panelY,0x3c),0x6a,0x39,focus==1,*c->originX,*c->originY);
    InfoLayoutDrawBorder(c->layout,0,Add(*c->panelX,0x1f5),Add(*c->panelY,0xa0),0x6a,0x39,focus==2,*c->originX,*c->originY);
}
static void ActionButton(const LiveActionButtons *c,uint8_t bit,int32_t label,int32_t focus,const MenuRect *rect)
{
    if (!(*c->enabledMask & bit)) return;
    const LiveActionPosition *p=&c->positions[*c->selectedPosition];
    MenuDrawCenteredRect(c->renderer,0x2c,label,rect,*c->font,0,p->x+4,p->y+4);
    p=&c->positions[*c->selectedPosition];
    MenuDrawBorderRect(c->renderer,1,rect,*c->focus==focus,p->x,p->y);
}
/* 0x004C5CE0: masks and positions are re-read after drawing calls. */
void UiActionButtonsDraw(const LiveActionButtons *c)
{
    ActionButton(c,4,0xcf,3,c->rect3);
    ActionButton(c,1,0xd0,1,c->rect1);
    ActionButton(c,2,0xd1,2,c->rect2);
}
