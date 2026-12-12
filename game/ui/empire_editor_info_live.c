#include "pharaoh/ui/empire_editor_info_live.h"
#include <stddef.h>
_Static_assert(sizeof(PharaohEmpireObjectRecord)==98,"object stride");
_Static_assert(sizeof(PharaohEmpireRouteRecord)==324,"route stride");
_Static_assert(offsetof(PharaohEmpireRouteRecord,path_length)==0x134,"route multiplier");
_Static_assert(offsetof(PharaohEmpireObjectRecord,text_align)==0x13,"label side");
_Static_assert(offsetof(PharaohEmpireObjectRecord,city_type)==0x18,"city type");
_Static_assert(offsetof(PharaohEmpireObjectRecord,name_id)==0x19,"city name");
_Static_assert(offsetof(PharaohEmpireObjectRecord,route_id)==0x1a,"city route");
_Static_assert(offsetof(PharaohEmpireObjectRecord,cost_to_open)==0x1c,"city cost");
_Static_assert(offsetof(PharaohEmpireObjectRecord,invasion_path_id)==0x3c,"invasion path");
_Static_assert(offsetof(PharaohEmpireObjectRecord,invasion_years)==0x3d,"invasion years");
_Static_assert(offsetof(PharaohEmpireRouteRecord,first_object)==0x13c,"first object");
_Static_assert(offsetof(PharaohEmpireRouteRecord,last_object)==0x13e,"last object");
_Static_assert(offsetof(PharaohEmpireRouteRecord,kind)==0x140,"route kind");
_Static_assert(offsetof(PharaohSpriteImageRecord,sprite_offset_x)==0x22,"image x offset");
_Static_assert(offsetof(PharaohSpriteImageRecord,sprite_offset_y)==0x24,"image y offset");
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t h(const PharaohEmpireEditorInfoLive *c){return *c->g.screen_height;}
static void fill(const PharaohEmpireEditorInfoLive *c,int32_t x,int32_t y,int32_t w,int32_t ht,uint16_t color){c->draw->fill_rect(c->draw->user_data,x,y,w,ht,color);}
static void raised(const PharaohEmpireEditorInfoLive *c,int32_t x,int32_t y,int32_t w){c->raised(c->user,x,y,w,20);}
static void sprite(const PharaohEmpireEditorInfoLive *c,int32_t id,int32_t x,int32_t y){c->draw->sprite(c->draw->user_data,id,x,y);}
static void center(const PharaohEmpireEditorInfoLive *c,int32_t group,int32_t entry,int32_t x,int32_t y,int32_t w,int32_t font,uint16_t color){c->draw->centered(c->draw->user_data,group,entry,x,y,w,font,color,*c->g.origin_x,*c->g.origin_y);}
static void text(const PharaohEmpireEditorInfoLive *c,int32_t entry,int32_t x,int32_t y,int32_t font){c->draw->text(c->draw->user_data,0x2c,entry,x,y,font,0,*c->g.origin_x,*c->g.origin_y);}
static void amount(const PharaohEmpireEditorInfoLive *c,int32_t value,int32_t x,int32_t y,int32_t w){c->centered_number(c->user,value,'@',c->number_suffix,x,y,w,c->g.fonts[0],0);}
static void multiline(const PharaohEmpireEditorInfoLive *c,int32_t entry,int32_t x,int32_t y,int32_t w,uint16_t color){c->multiline(c->user,0x2c,entry,x,y,w,c->g.fonts[0],color,*c->g.origin_x,*c->g.origin_y);}
static void route_number(const PharaohEmpireEditorInfoLive *c,int32_t value,int32_t x,int32_t y,uint16_t color){c->draw->number(c->draw->user_data,value,'@',c->route_suffix,x,y,c->g.fonts[0],color,*c->g.origin_x,*c->g.origin_y);}
static void preview_clip(const PharaohEmpireEditorInfoLive *c,int32_t y){*c->clip_left=0x126;*c->clip_right=0x17e;*c->clip_top=add(y,-0x67);*c->clip_bottom=add(y,-0xf);}
static void restore_clip(const PharaohEmpireEditorInfoLive *c,int edit){
    if(edit){*c->clip_top=*c->g.screen_width;*c->clip_bottom=h(c);}else{*c->clip_bottom=h(c);*c->clip_top=*c->g.screen_width;}
    *c->clip_left=0;*c->clip_right=0;
}
static PharaohSpriteImageRecord *image_record(const PharaohEmpireEditorInfoLive *c,int32_t id){return &c->images[id<*c->image_count?id:0];}
static void preview(const PharaohEmpireEditorInfoLive *c,int32_t id,int advance){
    fill(c,0x125,add(h(c),-0x68),90,90,0xffff);
    sprite(c,id,0x126,add(h(c),-0x67));
    PharaohSpriteImageRecord *r=image_record(c,id);
    if(r->animation_speed_id!=0){
        int32_t dx=r->sprite_offset_x,dy=r->sprite_offset_y;
        if(advance){uint8_t *frame=&r->preview_animation_frame;*frame=c->next_frame(c->user,id,*frame);r=image_record(c,id);}
        sprite(c,add(id,r->preview_animation_frame),add(0x126,dx),add(add(h(c),-0x67),dy));
    }
}
static void image_number(const PharaohEmpireEditorInfoLive *c,int32_t dy){amount(c,add(*c->selected_image,1),0xe1,add(h(c),dy),0x30);}
static void add_object(const PharaohEmpireEditorInfoLive *c){
    preview_clip(c,h(c));
    if(*c->object_mode==0)preview(c,*c->selected_image,0);
    restore_clip(c,0);
    fill(c,0x183,add(h(c),-0x6e),add(*c->g.screen_width,-0x198),0x62,0xc618);
    image_number(c,-0x1c);
    for(int32_t i=0;i<3;i++){
        uint16_t color=*c->object_mode==i?0xf800:0;
        raised(c,0x189,add(h(c),-0x6a+25*i),0xb4);
        center(c,0x2c,8+i,0x189,add(h(c),-0x66+25*i),0xb4,c->g.fonts[0],color);
    }
}
static void city_name(const PharaohEmpireEditorInfoLive *c,const PharaohEmpireObjectRecord *o,int32_t y){center(c,*c->alternate_names?0x15:0xc3,o->name_id,0x251,y,0xb4,c->g.fonts[0],0);}
static void resource_icon(const PharaohEmpireEditorInfoLive *c,const uint8_t *resource,int32_t x,int32_t row){
    c->inset(c->user,x-1,add(h(c),row-1),26,26);
    /* 0047D350 is XOR EAX,EAX; RET in this EXE. Its result is zero. */
    sprite(c,add(*c->resource_image_base,*resource),x,add(h(c),row));
}
static void edit_city(const PharaohEmpireEditorInfoLive *c,const PharaohEmpireObjectRecord *o){
    raised(c,0x189,add(h(c),-0x70),0xb4);
    center(c,0x27,o->city_type,0x189,add(h(c),-0x6c),0xb4,c->g.fonts[0],0);
    raised(c,0x251,add(h(c),-0x70),0xb4);
    city_name(c,o,add(h(c),-0x6c));
    raised(c,0x125,add(h(c),-0x70),100);
    center(c,0x56,o->text_align,0x125,add(h(c),-0x6c),100,c->g.fonts[0],0);
    text(c,0x20,0x189,add(h(c),-0x53),c->g.fonts[0]);
    raised(c,0x1c5,add(h(c),-0x57),0x32);
    amount(c,o->route_id,0x1c5,add(h(c),-0x53),0x32);
    if(o->city_type){raised(c,0x20b,add(h(c),-0x57),100);center(c,0x2c,0x21,0x20b,add(h(c),-0x53),100,c->g.fonts[0],0);}
    text(c,0x22,0x28d,add(h(c),-0x53),c->g.fonts[0]);
    raised(c,0x2bf,add(h(c),-0x57),0x50);
    amount(c,o->cost_to_open,0x2bf,add(h(c),-0x53),0x3c);
    if(!o->city_type){for(int i=0;i<7;i++){int x=399+27*i;resource_icon(c,&o->sold_resources[i],x,-0x3d);resource_icon(c,&o->sold_resources[7+i],x,-0x21);}return;}
    text(c,0x24,0x189,add(h(c),-0x37),c->g.fonts[0]);
    for(int i=0;i<8;i++)resource_icon(c,&o->sold_resources[i],0x20c+30*i,-0x3d);
    text(c,5,0x189,add(h(c),-0x1b),c->g.fonts[0]);
    for(int i=0;i<8;i++)resource_icon(c,&o->bought_resources[i],0x20c+30*i,-0x21);
}
static void edit_object(const PharaohEmpireEditorInfoLive *c){
    int32_t id=*c->selected_image;
    preview_clip(c,h(c));
    fill(c,0xe1,add(h(c),-0x36),0x30,0x14,0xf73b);image_number(c,-0x34);
    if(c->objects[*c->selected_object].kind==0)preview(c,id,1);
    restore_clip(c,1);fill(c,0x183,add(h(c),-0x6e),add(*c->g.screen_width,-0x198),0x62,0xf73b);
    image_number(c,-0x1c);
    const PharaohEmpireObjectRecord *o=&c->objects[*c->selected_object];
    *c->g.text_width=0;
    switch(o->kind){
    case 1:edit_city(c,o);break;
    case 3:
        text(c,0x45,0x189,add(h(c),-100),c->g.fonts[10]);
        text(c,0x46,0x1a7,add(h(c),-0x40),c->g.fonts[0]);
        raised(c,0x20b,add(h(c),-0x44),0x32);amount(c,o->invasion_path_id,0x20b,add(h(c),-0x40),0x32);
        text(c,0x47,0x1a7,add(h(c),-0x22),c->g.fonts[0]);
        raised(c,0x20b,add(h(c),-0x26),0x32);amount(c,o->invasion_years,0x20b,add(h(c),-0x22),0x32);break;
    case 2:raised(c,0x189,add(h(c),-0x54),0xb4);center(c,0xc4,o->name_id,0x189,add(h(c),-0x54),0xb4,*c->small_font,0);break;
    default:break;
    }
}
/* 0052E8C0 is a separate native tail target. Kept local here to cover modes 14/15. */
static void edit_route(const PharaohEmpireEditorInfoLive *c){
    const int32_t height=h(c);
    raised(c,0x189,add(height,-0x68),0xb4);
    uint16_t color=*c->g.focus==1?0xf800:0;
    *c->g.text_width=0;
    multiline(c,0x20,0x19d,add(height,-100),100,color);
    route_number(c,*c->selected_route,add(*c->g.text_width,0x19d),add(height,-100),color);
    raised(c,0x189,add(height,-0x4f),0xb4);
    uint8_t kind=c->routes[*c->selected_route].kind;
    multiline(c,kind==1?0xab:kind==2?0xaa:0xa9,0x19d,add(height,-0x4b),0xb4,0);
    raised(c,0x189,add(height,-0x1d),0xb4);*c->g.text_width=0;
    multiline(c,0xa8,0x19d,add(height,-0x19),0xb4,0);
    int32_t id=c->routes[*c->selected_route].first_object;
    if(id!=-1)city_name(c,&c->objects[id],add(h(c),-0x6c));
    id=c->routes[*c->selected_route].last_object;
    if(id!=-1)city_name(c,&c->objects[id],add(h(c),-0x58));
    fill(c,0x251,add(h(c),-0x44),0xb4,0x14,0xf73b);*c->g.text_width=0;
    multiline(c,0xad,0x251,add(h(c),-0x44),0xb4,0);
    const PharaohEmpireRouteRecord *r=&c->routes[*c->selected_route];
    route_number(c,(int32_t)((uint32_t)r->path_length*r->step),add(*c->g.text_width,0x251),add(h(c),-0x44),0);
}
void pharaoh_empire_editor_info_draw_live(const PharaohEmpireEditorInfoLive *c){
    switch(*c->mode){
    case 1:add_object(c);return;
    case 2:edit_object(c);return;
    case 4:case 9:case 10:case 11:case 12:case 13:c->hint(c->user);return;
    case 14:case 15:edit_route(c);return;
    default:return;
    }
}
