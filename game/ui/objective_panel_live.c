#include "pharaoh/ui/objective_panel_live.h"
static int32_t plus(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static void label(const MonumentsOverseerBurialGoodsForegroundContext *c,int32_t entry,int32_t x,int32_t y,int font){
    const PharaohWindowGlobals *w=c->window;const PharaohWindowDrawOperations *d=c->draw;
    d->text(d->user_data,199,entry,plus(*w->panel_x,x),plus(*w->panel_y,y),w->fonts[font],0,*w->origin_x,*w->origin_y);
}
/* Complete C translation of Pharaoh.exe 0x00537940. */
void MonumentsOverseerBurialGoodsDrawBackground(const MonumentsOverseerBurialGoodsBackgroundContext *c){
    const PharaohWindowGlobals *w=c->window;const PharaohWindowDrawOperations *d=c->draw;
    const int32_t resource=*c->resource;
    d->panel(d->user_data,plus(*w->panel_x,96),plus(*w->panel_y,144),30,15);
    d->sprite(d->user_data,plus(*c->resource_image_base,resource),plus(*w->panel_x,128),plus(*w->panel_y,160));
    d->centered(d->user_data,199,10,plus(*w->panel_x,128),plus(*w->panel_y,160),432,w->fonts[PHARAOH_FONT_TITLE],0,*w->origin_x,*w->origin_y);
    d->inner_panel(d->user_data,plus(*w->panel_x,112),plus(*w->panel_y,208),28,5,*w->origin_x,*w->origin_y);
    d->centered(d->user_data,13,4,plus(*w->panel_x,400),plus(*w->panel_y,341),160,w->fonts[PHARAOH_FONT_NORMAL],0,*w->origin_x,*w->origin_y);
}
/* Complete C translation of Pharaoh.exe 0x00537A50. */
void MonumentsOverseerBurialGoodsDrawForeground(const MonumentsOverseerBurialGoodsForegroundContext *c){
    const PharaohWindowGlobals *w=c->window;const PharaohWindowDrawOperations *d=c->draw;
    int32_t v=*c->amount;
    switch(*c->resource){case 0x18:case 0x19:case 0x1a:case 0x1e:case 0x23:case 0x1c:case 0xa:case 0x24:break;default:v=(int32_t)((uint32_t)v*100u);}
    *w->text_width=0;label(c,4,128,213,4);
    d->number(d->user_data,v,'@',c->suffix,plus(plus(*w->panel_x,*w->text_width),128),plus(*w->panel_y,213),w->fonts[4],0,*w->origin_x,*w->origin_y);
    label(c,5,338,213,*w->focus==1?6:4);label(c,8,338,238,*c->secondary_focus==10?6:4);label(c,9,338,263,*c->secondary_focus==11?6:4);
    d->centered(d->user_data,199,6,plus(*w->panel_x,128),plus(*w->panel_y,341),240,w->fonts[0],0,*w->origin_x,*w->origin_y);
    d->border(d->user_data,1,plus(*w->panel_x,128),plus(*w->panel_y,336),240,20,*w->focus==2,*w->origin_x,*w->origin_y);
    d->border(d->user_data,1,plus(*w->panel_x,400),plus(*w->panel_y,336),160,20,*w->focus==3,*w->origin_x,*w->origin_y);
}
