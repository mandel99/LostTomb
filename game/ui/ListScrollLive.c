#include "ui/ListScrollLive.h"
#include "core/PercentageAdjust.h"
#include "core/PercentageScale.h"
#include <string.h>
static int32_t Add(int32_t a,int32_t b) { return (int32_t)((uint32_t)a+(uint32_t)b); }
static int32_t Sub(int32_t a,int32_t b) { return (int32_t)((uint32_t)a-(uint32_t)b); }
static int32_t ScrollValue(const PlayerListScroll *c)
{
    return c->players[*c->currentPlayer].player.resourceScroll;
}
static int32_t ClickValue(const ListScrollInput *c,int32_t visible,int32_t left,int32_t right,int32_t top,int32_t bottom,int32_t travel,int32_t *value)
{
    int32_t count=*c->count;
    if(count<=visible || !*c->mouseActive) return 0;
    int32_t x=*c->mouseX, ox=*c->originX;
    if(x<Add(ox,left) || x>Add(ox,right)) return 0;
    int32_t oy=*c->originY,y=*c->mouseY;
    if(y<Add(oy,top) || y>Add(oy,bottom)) return 0;
    int32_t pos=Sub(Sub(y,oy),top);
    if(pos>travel) pos=travel;
    *value=AdjustByPercentage(Sub(count,visible),ScaleValueToPercent(pos,travel).value);
    return 1;
}
/* 0x0055BB90 */
uint32_t UiPlayerListScrollClick(const PlayerListScroll *c)
{
    int32_t value;
    if(!ClickValue(&c->input,15,0x250,0x26c,0x4e,0x16e,0x100,&value)) return 0;
    int32_t player=*c->currentPlayer;
    value=Add(value,1);
    *c->input.redraw=2;
    c->players[player].player.resourceScroll=value;
    return 1;
}
/* 0x0055A060 */
void UiPlayerListScrollDraw(const PlayerListScroll *c)
{
    int32_t count=*c->input.count,extra=Sub(count,15);
    if(extra<=0) return;
    int32_t value=ScrollValue(c),pct;
    if(value<=1) pct=0;
    else if(Add(value,14)>count) pct=100;
    else pct=ScaleValueToPercent(Sub(value,1),extra).value;
    int32_t dy=AdjustByPercentage(256,pct);
    int32_t y=Add(Add(*c->input.originY,dy),0x4e);
    int32_t x=Add(*c->input.originX,0x255);
    int32_t image=Add(*c->imageBase,0x27);
    (void)ImageDraw(c->drawing,image,x,y);
}
/* 0x005168E0 */
uint32_t UiProfileListScrollClick(const ListScrollInput *c,int32_t *scroll)
{
    int32_t value;
    if(!ClickValue(c,12,0x1d0,0x1f0,0x91,0x12c,0x82,&value)) return 0;
    *scroll=value;
    *c->redraw=2;
    return 1;
}
