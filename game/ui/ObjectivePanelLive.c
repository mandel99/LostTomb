#include "ui/ObjectivePanelLive.h"
#include "commerce/ResourceIds.h"
static int32_t Plus(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static void Label(const MonumentsOverseerBurialGoodsForegroundContext *c,int32_t entry,int32_t x,int32_t y,int font){
    const WindowGlobals *w=c->window;const WindowDrawOperations *d=c->draw;
    d->text(d->userData,199,entry,Plus(*w->panelX,x),Plus(*w->panelY,y),w->fonts[font],0,*w->originX,*w->originY);
}
/* Complete C translation of Pharaoh.exe 0x00537940. */
void MonumentsOverseerBurialGoodsDrawBackground(const MonumentsOverseerBurialGoodsBackgroundContext *c){
    const WindowGlobals *w=c->window;const WindowDrawOperations *d=c->draw;
    const int32_t resource=*c->resource;
    d->panel(d->userData,Plus(*w->panelX,96),Plus(*w->panelY,144),30,15);
    d->sprite(d->userData,Plus(*c->resourceImageBase,resource),Plus(*w->panelX,128),Plus(*w->panelY,160));
    d->centered(d->userData,199,10,Plus(*w->panelX,128),Plus(*w->panelY,160),432,w->fonts[FontTitle],0,*w->originX,*w->originY);
    d->innerPanel(d->userData,Plus(*w->panelX,112),Plus(*w->panelY,208),28,5,*w->originX,*w->originY);
    d->centered(d->userData,13,4,Plus(*w->panelX,400),Plus(*w->panelY,341),160,w->fonts[FontNormal],0,*w->originX,*w->originY);
}
/* Complete C translation of Pharaoh.exe 0x00537A50. */
void MonumentsOverseerBurialGoodsDrawForeground(const MonumentsOverseerBurialGoodsForegroundContext *c){
    const WindowGlobals *w=c->window;const WindowDrawOperations *d=c->draw;
    int32_t v=*c->amount;
    switch(*c->resource){case PlainStone:case Limestone:case Granite:case Sandstone:case Marble:case Chariots:case Weapons:case Deben:break;default:v=(int32_t)((uint32_t)v*100u);}
    *w->textWidth=0;Label(c,4,128,213,4);
    d->number(d->userData,v,'@',c->suffix,Plus(Plus(*w->panelX,*w->textWidth),128),Plus(*w->panelY,213),w->fonts[4],0,*w->originX,*w->originY);
    Label(c,5,338,213,*w->focus==1?6:4);Label(c,8,338,238,*c->secondaryFocus==10?6:4);Label(c,9,338,263,*c->secondaryFocus==11?6:4);
    d->centered(d->userData,199,6,Plus(*w->panelX,128),Plus(*w->panelY,341),240,w->fonts[0],0,*w->originX,*w->originY);
    d->border(d->userData,1,Plus(*w->panelX,128),Plus(*w->panelY,336),240,20,*w->focus==2,*w->originX,*w->originY);
    d->border(d->userData,1,Plus(*w->panelX,400),Plus(*w->panelY,336),160,20,*w->focus==3,*w->originX,*w->originY);
}
