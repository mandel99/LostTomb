#include "pharaoh/ui/empire_map_live.h"
#include "pharaoh/assets/sprite_pixel_conversion.h"
#include "pharaoh/editor/empire_editor_tool_ids.h"
#include "pharaoh/ui/window_ids.h"
#include "pharaoh/commerce/empire_queries.h"
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t mul(int32_t a,int32_t b){return (int32_t)((uint32_t)a*(uint32_t)b);}
static int16_t word(const void *p,unsigned off){const uint8_t *b=(const uint8_t *)p+off;return (int16_t)((uint16_t)b[0]|((uint16_t)b[1]<<8));}
static int32_t sx(const PharaohEmpireMapLive *c,int32_t x){return add(sub(x,*c->scroll_x),*c->inset_x);}
static int32_t sy(const PharaohEmpireMapLive *c,int32_t y){return add(sub(y,*c->scroll_y),*c->inset_y);}
static const PharaohSpriteImageRecord *img(const PharaohEmpireMapLive *c,int32_t id){return &c->images[id<*c->image_count?id:0];}
static void sprite(const PharaohEmpireMapLive *c,int32_t id,int32_t x,int32_t y){c->draw->sprite(c->draw->user_data,id,x,y);}
static void centered(const PharaohEmpireMapLive *c,int32_t name,int32_t x,int32_t y,uint16_t color){c->draw->centered(c->draw->user_data,0xc4,name,x,y,90,*c->font,color,*c->g->origin_x,*c->g->origin_y);}
static void number(const PharaohEmpireMapLive *c,int32_t value,int32_t x,int32_t y,uint16_t color){c->draw->number(c->draw->user_data,value,0x40,c->suffix,x,y,*c->font,color,*c->g->origin_x,*c->g->origin_y);}
static int32_t clamp_progress(int32_t p){return p<0?0:p>100?100:p;}
static void tick(int32_t *p){*p=add(*p,1);if(*p>100)*p=0;}
static void draw_path(const PharaohEmpireMapLive *c,const PharaohEmpireRouteRecord *r){
    if(r->path_length<=0||!r->path)return;
    for(int32_t i=0;i<r->path_length;i++){
        const uint8_t *p=(const uint8_t *)(uintptr_t)r->path+(size_t)i*6;
        sprite(c,add(*c->dots,1),sx(c,word(p,0)),sy(c,word(p,2)));
    }
}
static void path_position(const PharaohEmpireMapLive *c,const PharaohEmpireRouteRecord *r,int32_t progress,int32_t offset,int32_t *x,int32_t *y){
    int32_t len=r->path_length;
    if(len<1){*x=*y=0;return;}
    int32_t i=add(mul(len,clamp_progress(progress))/100,offset);
    if(i>=len)i=len-1;
    const uint8_t *p=(const uint8_t *)(uintptr_t)r->path+(ptrdiff_t)i*6;
    *x=sx(c,word(p,0));*y=sy(c,word(p,2));
}
static void event_marker(const PharaohEmpireMapLive *c,PharaohScenarioEvent *e,int32_t image,int32_t x,int32_t y){
    sprite(c,image,x,y);
    int32_t w=img(c,image)->width,h=img(c,image)->height;
    if(*c->marker_count<100){PharaohEmpireEventMarker *m=&c->markers[*c->marker_count];m->event_id=e->id;m->x=x;m->y=y;m->width=w;m->height=h;*c->marker_count=add(*c->marker_count,1);}
}
void pharaoh_empire_map_draw_live(const PharaohEmpireMapLive *c){
    void *u=c->draw->user_data;tick(c->animation);c->dash_blink(u);
    *c->view_width=sub(*c->display_width,mul(*c->inset_x,2));
    *c->view_height=sub(sub(*c->display_height,*c->inset_bottom),*c->inset_y);
    int32_t max=sub(*c->content_width,*c->view_width);if(max<=*c->scroll_x)*c->scroll_x=sub(max,1);
    max=sub(*c->content_height,*c->view_height);if(max<=*c->scroll_y)*c->scroll_y=sub(max,1);
    *c->draw_scroll_x=*c->scroll_x;*c->draw_scroll_y=*c->scroll_y;
    sprite(c,*c->background,*c->inset_x,*c->inset_y);
    *c->clip_right=sub(*c->display_width,*c->inset_x);*c->clip_left=*c->inset_x;
    *c->clip_top=*c->inset_y;*c->clip_bottom=sub(*c->display_height,*c->inset_bottom);
    uint16_t name_color=*c->pixel_mode==PHARAOH_SPRITE_PIXEL_MODE_RGB565?0x81c4:0x40e4,shadow=*c->pixel_mode==PHARAOH_SPRITE_PIXEL_MODE_RGB565?0xab0a:0x558a;
    for(int32_t i=0;i<200;i++){
        PharaohEmpireObjectRecord *o=&c->objects[i];if(!o->in_use)break;if(o->kind>=4)continue;
        int32_t x=word(o,4),y=word(o,6),id=o->image_id;
        if(o->kind==EmpireObjectLabel){centered(c,o->name_id,sx(c,x),sy(c,y),0);centered(c,o->name_id,sub(sx(c,x),1),sub(sy(c,y),1),shadow);continue;}
        if(o->kind==EmpireObjectInvasionPoint){if(*c->window==WindowWorldMap)continue;
            number(c,o->invasion_path_id,sub(sx(c,x),8),sub(sy(c,y),10),0);
            number(c,o->invasion_path_id,sub(sx(c,x),9),sub(sy(c,y),9),0xffff);
            number(c,o->invasion_years,add(sx(c,x),16),sub(sy(c,y),10),0);
            number(c,o->invasion_years,add(sx(c,x),15),sub(sy(c,y),9),0xf800);
        }
        sprite(c,id,sx(c,x),sy(c,y));
        if(o->kind!=EmpireObjectCity||!id)continue;
        c->city_route_probe(u,i);
        int32_t width=c->text_measure(u,*c->editor_names?0x15:0xc3,o->name_id,*c->font);
        int32_t lx,ly;uint8_t anchor=((const uint8_t *)o)[0x13];
        if(anchor==0){lx=sub(sx(c,x),width);ly=add(sy(c,y),img(c,id)->height/2);}
        else if(anchor==1){lx=add(sx(c,x),sub(img(c,id)->width,width)/2);ly=sub(sy(c,y),10);}
        else if(anchor==2){lx=add(sx(c,x),img(c,id)->width);ly=add(sy(c,y),img(c,id)->height/2);}
        else{lx=add(sx(c,x),sub(img(c,id)->width,width)/2);ly=add(add(sy(c,y),img(c,id)->height),5);}
        c->draw->text(u,*c->editor_names?0x15:0xc3,o->name_id,lx,ly,*c->font,name_color,*c->g->origin_x,*c->g->origin_y);
        if(o->city_type==EmpireCityPharaohTrade||o->city_type==EmpireCityEgyptianTrade||o->city_type==EmpireCityForeignTrade){
            int32_t base=*c->banner,bx=add(sx(c,x),img(c,id)->width/2),by=add(sy(c,y),img(c,id)->height);
            uint8_t frame=c->next_frame(u,base,((uint8_t *)o)[2]);((uint8_t *)o)[2]=frame;
            int32_t bid=add(base,frame);sprite(c,bid,bx,sub(by,img(c,bid)->height));
        }
    }
    if(*c->window==WindowEditorEmpireMap){
        PharaohEmpireObjectRecord *o=&c->objects[*c->selected_object];
        int32_t x=word(o,*c->expanded?0x14:4),y=word(o,*c->expanded?0x16:6);
        if(o->in_use){int32_t w=o->kind==EmpireObjectLabel?90:add(img(c,o->image_id)->width,8),h=o->kind==EmpireObjectLabel?20:add(img(c,o->image_id)->height,8);c->dashed_rect(u,sub(sx(c,x),4),sub(sy(c,y),4),w,h);}
    }
    if(*c->window==WindowEditorEmpireMap){
        for(int32_t i=0;i<50;i++){
            PharaohEmpireRouteRecord *r=&c->routes[i];if(r->point_count<2)r->in_use=0;if(!r->in_use)continue;
            if(i==*c->selected_route&&(*c->empire_tool==EmpireEditorToolNewRoute||*c->empire_tool==EmpireEditorToolRoutes)){
                if(r->path_length>0&&r->path){draw_path(c,r);for(int32_t j=0;j<r->point_count;j++)sprite(c,add(*c->dots,2),sx(c,word(r->points,6u*j)),sy(c,word(r->points,6u*j+2)));}
                tick(c->route_animation);int32_t x,y;path_position(c,r,*c->route_animation,0,&x,&y);sprite(c,r->kind==EmpireRouteSea?*c->ship:*c->land,x,y);
            }else draw_path(c,r);
        }
    }else{
        for(int32_t i=0;i<50;i++){PharaohEmpireRouteRecord *r=&c->routes[i];if(r->point_count<2)r->in_use=0;if(r->in_use&&pharaoh_empire_city_is_trade_route_open(c->cities,(uint32_t)i))draw_path(c,r);}
    }
    *c->marker_count=0;
    for(PharaohScenarioEvent *e=c->next_invasion(u,0,0);e;e=c->next_invasion(u,e,0)){
        if(!c->event_running(u,e))continue;
        int32_t remaining=c->months_remaining(u,e),route=e->invasion.value; /* the invading army's empire route */if(route<0||route>=50)continue;
        PharaohEmpireRouteRecord *r=&c->routes[route];int32_t months=pharaoh_empire_route_travel_months(r);
        if(remaining>months||months<=0)continue;
        int32_t percent=sub(100,mul(remaining,100)/months);if(percent>100)percent=0;
        int32_t offset=sub(*c->animation,50)/4;if(offset<0)offset=0;
        int32_t x,y;path_position(c,r,percent,offset,&x,&y);event_marker(c,e,r->kind==EmpireRouteSea?*c->ship:*c->land,x,y);
    }
    for(PharaohScenarioEvent *e=c->next_request(u,0);e;e=c->next_request(u,e)){
        int32_t route,percent,aux;uint8_t flag;
        if(e->item_runtime_value!=0x25||!c->request_progress(u,e,&route,&percent,&flag,&aux)||route<0||route>=50)continue;
        int32_t x,y;path_position(c,&c->routes[route],percent,0,&x,&y);event_marker(c,e,flag?*c->land:*c->ship,x,y);
    }
    *c->clip_left=0;*c->clip_right=*c->g->screen_width;*c->clip_top=0;*c->clip_bottom=*c->g->screen_height;
}
