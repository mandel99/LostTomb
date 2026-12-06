#include "pharaoh/ui/resource_list_live.h"
#include <stddef.h>
_Static_assert(sizeof(PharaohSquareButtonRecord)==24,"native scroll button stride");
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static uint8_t *player(const PharaohResourceListLive *c){return c->players+(size_t)*c->current_player*0x49d8u;}
static int32_t read32(const uint8_t *p){return (int32_t)((uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24));}
static int16_t read16(const uint8_t *p){uint16_t w=(uint16_t)(p[0]|((uint16_t)p[1]<<8));return (int16_t)(w<32768u?(int32_t)w:(int32_t)w-65536);}
static void write32(uint8_t *p,int32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)((uint32_t)v>>(8*i));}
static int32_t x(const PharaohResourceListLive *c,int32_t a){return add(*c->g->panel_x,a);}
static int32_t y(const PharaohResourceListLive *c,int32_t a){return add(*c->g->panel_y,a);}
static int32_t font(const PharaohResourceListLive *c){return c->g->fonts[PHARAOH_FONT_HEADING];}
/* Selector entries reconstructed from the legacy body; the source archive
   does not contain raw table bytes at 55ACCC/55ACE0/55ACF4/55AD08/55AD1C. */
static int special(int32_t r){return r==24||r==25||r==26||r==30||r==35;}
static int unit(int32_t r){return special(r)||r==10||r==28||r==36;}
static void text(const PharaohResourceListLive *c,int32_t group,int32_t entry,int32_t dx,int32_t dy,int32_t f){
    c->draw->text(c->draw->user_data,group,entry,x(c,dx),y(c,dy),f,0,*c->g->origin_x,*c->g->origin_y);
}
static void center_num(const PharaohResourceListLive *c,int32_t value,int32_t dx,int32_t dy){
    c->number_centered(c->draw->user_data,value,'@',c->number_suffix,x(c,dx),y(c,dy),100,font(c),0);
}
static void number(const PharaohResourceListLive *c,int32_t value,int32_t dx,int32_t dy){
    c->draw->number(c->draw->user_data,value,'@',c->number_suffix,x(c,dx),y(c,dy),font(c),0,*c->g->origin_x,*c->g->origin_y);
}
static void panel(const PharaohResourceListLive *c,int32_t dx,int32_t dy,int32_t w,int32_t h){
    c->draw->inner_panel(c->draw->user_data,x(c,dx),y(c,dy),w,h,*c->g->origin_x,*c->g->origin_y);
}
static void border(const PharaohResourceListLive *c,int32_t dx,int32_t dy,int32_t w,int32_t h,int32_t flags){
    c->draw->border(c->draw->user_data,0,x(c,dx),y(c,dy),w,h,flags,*c->g->origin_x,*c->g->origin_y);
}
static void scroll(const PharaohResourceListLive *c,PharaohSquareButtonRecord *b,int32_t dx,int32_t dy){
    void *u=c->draw->user_data;
    c->square_focus(u,x(c,dx),y(c,dy),b,1,10);
    c->square_input(u,x(c,dx),y(c,dy),b,1);
    c->square_draw(u,x(c,dx),y(c,dy),b,1);
}
static uint32_t query(const PharaohResourceListLive *c,int32_t r,int32_t kind){
    /* Bind the current player's Ra WORDs on every native query. */
    const uint8_t *p=player(c)+0x4984;
    int16_t a=read16(p),b=read16(p+2),d=read16(p+4);
    switch(kind){
        case 0:return pharaoh_empire_can_import_resource(c->cities,c->limits,r,a,b,d);
        case 1:return pharaoh_empire_can_export_resource(c->cities,c->limits,r,a,b,d);
        case 2:return pharaoh_empire_can_import_resource_potentially(c->cities,c->limits,r,a,b,d);
        default:return pharaoh_empire_can_export_resource_potentially(c->cities,c->limits,r,a,b,d);
    }
}
static void availability(const PharaohResourceListLive *c,int32_t r,int32_t dy,int32_t f){
    int32_t entry;
    /* Repeated queries are intentional; do not cache them. */
    if(query(c,r,0)&&query(c,r,1))entry=0x21;
    else if(query(c,r,0))entry=0x1f;
    else if(query(c,r,1))entry=0x20;
    else {
        if(query(c,r,3)&&query(c,r,2))entry=0x24;
        else if(query(c,r,2))entry=0x22;
        else if(query(c,r,3))entry=0x23;
        else return;
        f=c->g->fonts[PHARAOH_FONT_F94];
    }
    text(c,0x36,entry,0x144,dy,f);
}
static void luxury(const PharaohResourceListLive *c,int32_t mode,int32_t row,int32_t dy,int32_t counts[16]){
    int32_t n=pharaoh_empire_count_luxury_goods_kinds(c->luxury,counts);
    text(c,0x36,mode==1?5:0x25,0x144,dy,font(c));
    if(mode==1)number(c,(int32_t)read16(player(c)+0x2894)*100,add(0x144,*c->g->text_width),dy);
    if(n==1){
        for(int i=0;i<16;++i)if(counts[i]!=0){text(c,0x17,0x27+i,add(0x144,*c->g->text_width),dy,font(c));break;}
    }else if(n!=0){
        /* Native writes the bottom marker first, then the top marker. */
        *c->luxury_marker_bottom=(uint16_t)(row*22+0x4c);
        *c->luxury_marker_top=(uint16_t)(row*22+0x38);
        text(c,0x36,0x2d,add(0x144,*c->g->text_width),dy,font(c));
    }
}
static void trade_row(const PharaohResourceListLive *c,int32_t r,int32_t row,int32_t dy,int32_t counts[16]){
    int32_t stock=read32(player(c)+0x48f0+4*r);
    if(unit(r))stock/=100;
    center_num(c,stock,0x8c,dy);
    if(read32(player(c)+0x2a88+4*r)!=0)text(c,0x36,3,0xe8,dy,font(c));
    int32_t f=font(c);
    int16_t mode=read16(player(c)+0x2826+2*r);
    switch(mode){
        case 0:availability(c,r,dy,f);return;
        case 1:case 2:{
            *c->g->text_width=0;
            if(mode==1&&r==19){*c->g->text_width=0;luxury(c,mode,row,dy,counts);return;}
            text(c,0x36,mode==1?5:6,0x144,dy,f);
            int32_t value=(int32_t)read16(player(c)+0x286e + 2*r)*100;
            if(unit(r))value/=100;
            if(mode==1&&special(r))c->amount(c->draw->user_data,8,0x38,value,x(c,add(0x144,*c->g->text_width)),y(c,dy),font(c),0);
            else number(c,value,add(0x144,*c->g->text_width),dy);
            return;
        }
        case 3:
            if(r==19){*c->g->text_width=0;luxury(c,mode,row,dy,counts);}
            else text(c,0x36,0x25,0x144,dy,f);
            return;
        default:text(c,0x36,0x26,0x144,dy,f);return;
    }
}
void pharaoh_resource_list_draw_live(const PharaohResourceListLive *c){
    const PharaohWindowGlobals *g=c->g;const PharaohWindowDrawOperations *o=c->draw;
    uint8_t *scroll_field=player(c)+0x4834;
    int32_t start=read32(scroll_field),n=*c->resource_count;
    int32_t counts[16]={0};
    if(add(sub(n,start),1)<15)write32(scroll_field,sub(n,14));
    if(read32(scroll_field)<1)write32(scroll_field,1);
    start=read32(scroll_field);
    if(*g->open_ticks<=5)return;
    panel(c,0x10,0x34,0x24,0x15);
    if(*c->resource_count>=15){scroll(c,c->up,0x23d,0x34);scroll(c,c->down,0x255,0x16c);panel(c,0x251,0x4c,2,0x12);}
    *c->luxury_marker_top=0;*c->luxury_marker_bottom=0;
    /* Native executes at least one row, even when count is zero. */
    for(int32_t row=0;row<15;++row){
        int32_t r=c->resource_ids[start-1],dy=row*22+0x3d;
        o->sprite(o->user_data,add(*c->resource_image_base,r),x(c,0x16),y(c,row*22+0x39));
        if(row==sub(*g->focus,4))border(c,0x14,row*22+0x36,0x23a,0x18,1);
        int32_t f=read16(player(c)+0x28b6+2*r)==1?g->fonts[PHARAOH_FONT_HIGHLIGHT]:font(c);
        text(c,0x17,r,0x2c,dy,f);
        if(player(c)[0x49cc]==0)trade_row(c,r,row,dy,counts);
        else {
            center_num(c,c->prices[r].first,0xaf,dy);
            center_num(c,c->prices[r].second,0x113,dy);
            text(c,0x36,special(r)?0x31:r==10?0x2f:r==28?0x30:0x32,0x1a9,dy,font(c));
        }
        start=add(start,1);
        if(start>*c->resource_count)break;
    }
    border(c,0x18e,0x18c,200,24,*g->focus==1);
    o->centered(o->user_data,0x36,player(c)[0x49cc]?0x2e:2,x(c,400),y(c,0x192),200,g->fonts[PHARAOH_FONT_NORMAL],0,*g->origin_x,*g->origin_y);
    border(c,0x62,0x18c,200,24,*g->focus==2);
    o->centered(o->user_data,0x36,0x1e,x(c,100),y(c,0x192),200,g->fonts[PHARAOH_FONT_NORMAL],0,*g->origin_x,*g->origin_y);
    c->finish(o->user_data);
}
