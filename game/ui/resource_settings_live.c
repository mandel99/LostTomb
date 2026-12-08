#include "pharaoh/ui/resource_settings_live.h"
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t read32(const uint8_t*p){return (int32_t)((uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24));}
static int16_t read16(const uint8_t*p){return (int16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));}
static void write32(uint8_t*p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8));}
static uint8_t*player(const PharaohResourceSettingsLive*c){return c->players+(uint32_t)*c->current_player*0x49d8u;}
static int16_t field16(const PharaohResourceSettingsLive*c,unsigned off){return read16(player(c)+off+(uint32_t)*c->resource*2u);}
static int32_t field32(const PharaohResourceSettingsLive*c,unsigned off){return read32(player(c)+off+(uint32_t)*c->resource*4u);}
static int32_t x(const PharaohResourceSettingsLive*c,int32_t d){return add(*c->g.panel_x,d);}
static int32_t y(const PharaohResourceSettingsLive*c,int32_t d){return add(*c->g.panel_y,d);}
static int32_t cx(const PharaohResourceSettingsLive*c,int32_t d){return add(x(c,d),*c->g.text_width);}
/* Native resource switch maps: 55BB14, 55BB28, 55BB3C, 55BB50, 55BB64. */
static int special(int32_t r){return r==24||r==25||r==26||r==30||r==35;}
static int units(int32_t r){return special(r)||r==28||r==10||r==36;}
static void text(const PharaohResourceSettingsLive*c,int32_t e,int32_t xp,int32_t yp){c->draw->text(c->draw->user_data,0x36,e,xp,yp,c->g.fonts[0],0,*c->g.origin_x,*c->g.origin_y);}
static void centered(const PharaohResourceSettingsLive*c,int32_t e,int32_t dx,int32_t dy,int32_t width){c->draw->centered(c->draw->user_data,0x36,e,x(c,dx),y(c,dy),width,c->g.fonts[0],0,*c->g.origin_x,*c->g.origin_y);}
static void number(const PharaohResourceSettingsLive*c,int32_t v,int32_t xp,int32_t yp){c->draw->number(c->draw->user_data,v,'@',c->number_suffix,xp,yp,c->g.fonts[0],0,*c->g.origin_x,*c->g.origin_y);}
static void amount(const PharaohResourceSettingsLive*c,int32_t v,int32_t xp,int32_t yp){c->amount(c->user,8,0x38,v,xp,yp,c->g.fonts[0],0);}
static void border(const PharaohResourceSettingsLive*c,int32_t dx,int32_t dy,int32_t w,int32_t h,int32_t flags){c->draw->border(c->draw->user_data,0,x(c,dx),y(c,dy),w,h,flags,*c->g.origin_x,*c->g.origin_y);}
static int import_label(const PharaohResourceSettingsLive*c,int*on){
    if(c->can_import(c->user,*c->resource))return 0x27;
    int32_t e=c->potential_import(c->user,*c->resource)?0x22:0x29;*on=0;return e;
}
static int export_label(const PharaohResourceSettingsLive*c,int*on){
    if(c->can_export(c->user,*c->resource))return 0x28;
    int32_t e=c->potential_export(c->user,*c->resource)?0x23:0x2a;*on=0;return e;
}
static void industry(const PharaohResourceSettingsLive*c,int32_t i){
    *c->g.text_width=0;
    if(!c->can_produce(c->user,i)){text(c,0x19,x(c,0x62),y(c,0xac));return;}
    int32_t total=c->industry_total[i];
    if(total<=0){text(c,7,x(c,0x62),y(c,0xac));return;}
    int32_t e;
    if(field16(c,0x28b6)==1){number(c,total,x(c,0x62),y(c,0xac));e=c->industry_total[i]==1?10:11;}
    else if(total==c->industry_active[i]){number(c,total,x(c,0x62),y(c,0xac));e=c->industry_total[i]==1?8:9;}
    else{
        number(c,c->industry_active[i],x(c,0x62),y(c,0xac));
        text(c,0xc,cx(c,0x62),y(c,0xac));
        number(c,sub(c->industry_total[i],c->industry_active[i]),cx(c,0x62),y(c,0xac));
        e=c->industry_active[i]==1?0xd:0xe;
    }
    text(c,e,cx(c,0x62),y(c,0xac));
}
/* The centered labels sit at 0x26 and 0x14E, not at one offset from dx. */
static void trade_state(const PharaohResourceSettingsLive*c,int32_t e,int32_t status,int32_t dx,int32_t centered_dx){
    if(field16(c,0x2826)!=status){centered(c,e,centered_dx,0xdd,200);return;}
    *c->g.text_width=0;
    text(c,e,x(c,dx+0x1f),y(c,0xdd));
    int32_t r=*c->resource, n=field16(c,0x286e);
    if(special(r))amount(c,n,cx(c,dx+0x18),y(c,0xdd));
    else number(c,units(r)?n:n*100,cx(c,dx+0x1a),y(c,0xdd));
}
/* 0055AD30 */
void pharaoh_resource_settings_draw_live(const PharaohResourceSettingsLive*c){
    const PharaohWindowDrawOperations*d=c->draw;
    write32(player(c)+0x4838,1);
    d->panel(d->user_data,x(c,0x10),y(c,0x80),0x26,0xf);
    d->sprite(d->user_data,add(*c->resource_image_base,*c->resource),x(c,0x1a),y(c,0x88));
    d->text(d->user_data,0x17,*c->resource,x(c,0x3c),y(c,0x89),c->g.fonts[PHARAOH_FONT_TITLE],0,*c->g.origin_x,*c->g.origin_y);
    int imp_on=1,exp_on=1,imp,exp;
    switch(field16(c,0x2826)){
    case 0:imp=import_label(c,&imp_on);exp=export_label(c,&exp_on);break;
    case 1:imp=0x13;exp=export_label(c,&exp_on);break;
    case 2:exp=0x14;imp=import_label(c,&imp_on);break;
    case 3:imp=0x2b;exp=export_label(c,&exp_on);break;
    default:exp=0x2c;imp=import_label(c,&imp_on);break;
    }
    int32_t i=*c->resource==9?1:*c->resource;
    industry(c,i);
    int32_t r=*c->resource, stock=field32(c,0x48f0);
    *c->g.text_width=0;
    if(special(r))amount(c,stock/100,x(c,0x62),y(c,0xc0));
    else number(c,units(r)?stock/100:stock,x(c,0x62),y(c,0xc0));
    text(c,0xf,cx(c,0x62),y(c,0xc0));
    /* If import was focused but disabled, the native path skips the second focus comparison. */
    int32_t focus=*c->trade_focus;
    if(imp_on)border(c,0x1a,0xd4,0x123,0x1e,focus==1?0xf800:0);
    if(exp_on)border(c,0x141,0xd4,0x123,0x1e,(!(focus==1&&!imp_on)&&*c->trade_focus==2)?0xf800:0);
    trade_state(c,imp,1,0,0x26);
    trade_state(c,exp,2,0x12c,0x14e);
    if(c->industry_total[i]>0){
        border(c,0x62,0xfa,0x1b0,0x1e,*c->g.focus!=0);
        centered(c,field16(c,0x28b6)==0?0x10:0x11,0x72,0x103,400);
    }
    border(c,0x62,0x120,0x1b0,0x32,*c->stockpile_focus!=0);
    int32_t label=field32(c,0x2a88)==0?0x1c:0x1a;
    centered(c,label,0x72,0x128,400);
    centered(c,label+1,0x72,0x13c,400);
}
