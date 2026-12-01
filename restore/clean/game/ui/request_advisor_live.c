#include "pharaoh/ui/request_advisor_live.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohScenarioEvent,item_runtime_value)==4,"request item");
_Static_assert(offsetof(PharaohScenarioEvent,amount_runtime_value)==12,"request amount");
_Static_assert(offsetof(PharaohScenarioEvent,route_runtime_value)==28,"request route");
_Static_assert(sizeof(PharaohEmpireCityRecord)==106,"empire city stride");
_Static_assert(offsetof(PharaohEmpireCityRecord,name_id)==3,"city name");
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t mul(int32_t a,int32_t b){return (int32_t)((uint32_t)a*(uint32_t)b);}
static int32_t read32(const uint8_t*p){return (int32_t)((uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24));}
static const uint8_t*player(const PharaohRequestAdvisorLive*c){return c->players+(uint32_t)*c->current_player*0x49d8u;}
static int32_t x(const PharaohRequestAdvisorLive*c,int32_t d){return add(*c->g.panel_x,d);}
static int32_t y(const PharaohRequestAdvisorLive*c,int32_t d){return add(*c->g.panel_y,d);}
static int32_t cursor_x(const PharaohRequestAdvisorLive*c,int32_t d){return add(x(c,d),*c->g.text_width);}
/* Three native byte switch maps at 524800, 524814, 524828 agree. */
static int unscaled(int32_t r){return r==24||r==25||r==26||r==30||r==35;}
static void text(const PharaohRequestAdvisorLive*c,int32_t group,int32_t entry,int32_t xp,int32_t yp,int32_t font){c->draw->text(c->draw->user_data,group,entry,xp,yp,c->g.fonts[font],0,*c->g.origin_x,*c->g.origin_y);}
static void number(const PharaohRequestAdvisorLive*c,int32_t n,int32_t xp,int32_t yp,int32_t font){c->draw->number(c->draw->user_data,n,'@',c->number_suffix,xp,yp,c->g.fonts[font],0,*c->g.origin_x,*c->g.origin_y);}
static void multiline(const PharaohRequestAdvisorLive*c,int32_t entry,int32_t xp,int32_t yp,int32_t w,int32_t font){c->multiline(c->user,0x34,entry,xp,yp,w,c->g.fonts[font],0,*c->g.origin_x,*c->g.origin_y);}
static void request_border(const PharaohRequestAdvisorLive*c,int32_t row){c->draw->border(c->draw->user_data,0,x(c,0x26),y(c,row+0x60),0x230,0x28,0,*c->g.origin_x,*c->g.origin_y);}
static void draw_route(const PharaohRequestAdvisorLive*c,const PharaohScenarioEvent*e,int32_t row){
    int32_t city=c->route_city(c->user,e->route_runtime_value);
    int32_t amount=e->amount_runtime_value;
    int32_t months=c->months_until_due(c->user,e);
    request_border(c,row);
    int32_t route=e->route_runtime_value;
    int sea=route>=0&&route<50&&c->route_records[route*0x144]==2;
    c->draw->sprite(c->draw->user_data,add(*c->route_image_base,sea),x(c,0x32),y(c,row+0x6a));
    *c->g.text_width=0;
    text(c,0x34,sea?0x50:0x48,x(c,0x50),y(c,row+0x66),PHARAOH_FONT_HEADING);
    text(c,*c->alternate_city_names?0x15:0xc3,c->cities[city].name_id,cursor_x(c,0x50),y(c,row+0x66),PHARAOH_FONT_HEADING);
    *c->g.text_width=0;
    text(c,0x34,amount<46?0x49:amount<89?0x4a:0x4b,x(c,0x50),y(c,row+0x78),PHARAOH_FONT_HEADING);
    c->amount(c->user,8,4,months,cursor_x(c,0x50),y(c,row+0x78),c->g.fonts[PHARAOH_FONT_HEADING],0);
}
static void draw_goods(const PharaohRequestAdvisorLive*c,const PharaohScenarioEvent*e,int32_t row){
    int32_t amount=e->amount_runtime_value,r=e->item_runtime_value;
    if(!unscaled(r)&&r!=28&&r!=10&&r!=36)amount=mul(amount,100);
    request_border(c,row);
    c->draw->sprite(c->draw->user_data,add(*c->resource_image_base,r==36?21:r),x(c,0x28),y(c,row+0x64));
    *c->g.text_width=0;
    number(c,amount,x(c,0x42),y(c,row+0x66),PHARAOH_FONT_HEADING);
    int32_t label=(unscaled(r)||((r==28||r==10)&&amount>1))?add(r,0x36):r;
    text(c,0x17,label,cursor_x(c,0x42),y(c,row+0x66),PHARAOH_FONT_HEADING);
    /* Native pushes drawing coordinates/font before querying the event's months. */
    int32_t yp=y(c,row+0x66),xp=x(c,0x136),font=c->g.fonts[PHARAOH_FONT_HEADING];
    int32_t months=c->months_left(c->user,e);
    c->amount(c->user,8,4,months,xp,yp,font,0);
    text(c,0xc,2,cursor_x(c,0x136),y(c,row+0x66),PHARAOH_FONT_HEADING);
    *c->g.text_width=0;
    int32_t available;
    if(r==36){
        number(c,read32(player(c)+0xc),x(c,0x28),y(c,row+0x78),PHARAOH_FONT_HEADING);
        text(c,0x34,0x2c,cursor_x(c,0x28),y(c,row+0x78),PHARAOH_FONT_HEADING);
        available=read32(player(c)+0xc); /* reread after text callback */
    }else{
        available=read32(player(c)+0x48f0+(uint32_t)r*4u);
        if(unscaled(r)||r==28||r==10)available/=100;
        number(c,available,x(c,0x28),y(c,row+0x78),PHARAOH_FONT_HEADING);
        text(c,0x34,0x2b,cursor_x(c,0x28),y(c,row+0x78),PHARAOH_FONT_HEADING);
    }
    text(c,0x34,available<amount?0x30:0x2f,cursor_x(c,0x50),y(c,row+0x78),PHARAOH_FONT_HEADING);
}
/* 00523EA0 */
void pharaoh_request_advisor_draw_live(const PharaohRequestAdvisorLive*c){
    const PharaohWindowDrawOperations*d=c->draw;
    c->update_gift_costs(c->user);
    int32_t ticks=sub(5,*c->g.open_ticks),ox=*c->g.origin_x,oy=*c->g.origin_y;
    *c->g.panel_x=ox;*c->g.panel_y=oy;*c->g.panel_width=40;*c->g.panel_height=27;
    if(ticks>=5)return;
    if(ticks>0){d->rect(d->user_data,add(ox,ticks*16),add(oy,ticks*8),(40-2*ticks)*16,(27-2*ticks)*16,0);return;}
    d->panel(d->user_data,ox,oy,40,27);
    d->sprite(d->user_data,add(*c->advisor_image_base,2),x(c,10),y(c,10));
    *c->g.text_width=0;
    text(c,0x34,0x51,x(c,0x3c),y(c,12),PHARAOH_FONT_TITLE);
    int32_t xp=cursor_x(c,0x3c),yp=y(c,12),font=c->g.fonts[PHARAOH_FONT_TITLE];
    const uint8_t*name=c->player_name(c->user);
    c->draw_name(c->user,name,xp,yp,font,0);
    *c->g.text_width=0;
    text(c,0x34,0,x(c,0x3c),y(c,0x2c),PHARAOH_FONT_NORMAL);
    number(c,read32(player(c)+0x42d8),cursor_x(c,0x3c),y(c,0x2c),PHARAOH_FONT_NORMAL);
    multiline(c,read32(player(c)+0x42d8)/5+0x16,x(c,0x3c),y(c,0x3c),0x220,PHARAOH_FONT_NORMAL);
    d->inner_panel(d->user_data,x(c,0x20),y(c,0x5a),0x24,0xe,*c->g.origin_x,*c->g.origin_y);
    int32_t row=0;
    for(const PharaohScenarioEvent*e=c->next_request(c->user,0);e;e=c->next_request(c->user,e)){
        if(!c->enabled(c->user,e))continue;
        if(row>=210)break;
        if(e->item_runtime_value==37)draw_route(c,e,row);else draw_goods(c,e,row);
        row+=42;
    }
    if(row==0)multiline(c,0x15,x(c,0x40),y(c,0xa0),0x200,PHARAOH_FONT_HEADING);
}
