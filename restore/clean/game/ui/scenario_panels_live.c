#include "pharaoh/ui/scenario_panels_live.h"
#include "pharaoh/ui/window_ids.h"
#include "pharaoh/runtime/platform_measure_speed.h"
#include "pharaoh/scenario/definition_counts.h"
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static void reject(const PharaohScenarioPermissionPanelLive *c,int32_t id,uint32_t key){
    c->allowed[id]=0;pharaoh_popup_window_open(c->popup,key,pharaoh_actor_walking_no_operation,1);
}
#define ACTIVE(id) (c->allowed[id]!=0 && *c->window!=WindowPopup)
#define CHECK(id) c->prerequisite(d->user,id)
#define O *d->origin_x,*d->origin_y
void pharaoh_scenario_permission_panel_live(const PharaohScenarioPermissionPanelLive *c){
    const PharaohScenarioPanelDrawLive *d=&c->draw;
    int32_t ox=*d->origin_x,oy=*d->origin_y,x=add(ox,16),y=add(oy,32);
    static const int32_t flags[]={22,14,45,16,17,41,42}; /* verified offsets from 784CE0 */
    static const int32_t req[]={17,15,8,23,23,29,28};
    static const uint32_t keys[]={0x36,0x38,0x8b,0x3a,0x3c,0x40,0x44};
    for(int32_t i=0;i<7;++i){if(ACTIVE(flags[i])&&(!CHECK(req[i])||(i==2&&!CHECK(9))))reject(c,flags[i],keys[i]);}
    if(ACTIVE(37)){
        if(!c->allowed[36]){reject(c,37,0x48);return;}
        if(!c->allowed[41]&&!CHECK(10)){reject(c,37,0x54);*c->redraw=1;return;}
    }
    if(ACTIVE(38)&&!c->allowed[36]){reject(c,38,0x4a);return;}
    if(ACTIVE(39)){
        if(!c->allowed[36]){reject(c,39,0x4c);return;}
        if(!c->allowed[42]&&!CHECK(28)){reject(c,39,0x56);*c->redraw=1;return;}
    }
    if(ACTIVE(40)&&!c->allowed[36])reject(c,40,0x4e);
    d->panel(d->user,x,y,38,26);
    d->language(d->user,44,47,add(ox,26),add(oy,42),*d->title_font,0,O);
    d->centered(d->user,13,3,x,add(oy,424),608,*d->normal_font,0,O);
    for(int32_t i=2;i<pharaoh_scenario_allowed_building_count();++i){int32_t j=i-2,id=c->display_ids[j];int32_t dx=j<16?9:j<32?208:407;
        int32_t dy=-270+j*20+(j<16?320:j<32?0:-320);int32_t xx=add(x,dx),yy=add(y,dy);
        pharaoh_graphics_draw_rect(c->graphics,xx,yy,190,18,*d->focus==i-1?0xfac1:0);
        d->centered(d->user,67,id,xx,add(yy,4),190,c->allowed[id]?*d->normal_font:*d->disabled_font,0,O);
    }
}
void pharaoh_scenario_trade_price_panel_live(const PharaohTradePricePanelLive *c){
    const PharaohScenarioPanelDrawLive *d=&c->draw;
    int32_t x=add(*d->origin_x,-19),y=*d->origin_y;
    d->panel(d->user,x,y,43,16);
    d->language(d->user,44,204,add(x,10),add(y,9),*d->title_font,0,O);
    static const int32_t offsets[]={84,109,159,184};
    for(int32_t i=0;i<4;++i)d->language(d->user,44,205+(i&1),add(x,10),add(y,offsets[i]),*d->normal_font,0,O);
    int32_t col=1,ordinal=2;
    for(int32_t i=0;i<33;++i,ordinal+=2){int32_t id=c->display_ids[i];if(id<=0||id==27||id>=36)continue;
        if(id==18)col=1;
        int32_t row=id>=18?3:0,xx=add(x,35*col),yy=add(y,25*row);
        c->sprite(d->user,add(*c->image_base,id),add(xx,40),add(y,50+26*row));xx=add(xx,34);
        c->border(d->user,0,xx,add(yy,80),35,20,*d->focus==ordinal-1,O);
        c->border(d->user,0,xx,add(yy,105),35,20,*d->focus==ordinal,O);
        if(!c->any_sells(d->user,id)&&!c->any_buys(d->user,id)){
            d->language(d->user,18,6,xx,add(yy,85),*d->small_font,0,O);
            d->language(d->user,18,6,xx,add(yy,110),*d->small_font,0,O);
        }else{
            c->number_centered(d->user,c->prices[id].buy,'@',c->suffix,xx,add(yy,85),30,*d->small_font,0);
            c->number_centered(d->user,c->prices[id].sell,'@',c->suffix,xx,add(yy,110),30,*d->small_font,0);
        }
        ++col;
    }
    c->menu_border(d->user,0,c->finish_rect,*d->focus==67,0,0);
    c->language_rect(d->user,44,211,c->finish_rect,*d->normal_font,0,5,8,O);
    d->centered(d->user,13,1,x,add(y,209),608,*d->normal_font,0,O);
}
