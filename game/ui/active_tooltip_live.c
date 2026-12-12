#include "pharaoh/ui/active_tooltip_live.h"
#include "pharaoh/commerce/resource_ids.h"
#include "pharaoh/ui/window_ids.h"
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static void rich_draw(const PharaohActiveTooltipLive *c,int32_t dy,int32_t calc){
    const PharaohTooltipGoodsDrawing *d=c->drawing;
    pharaoh_rich_text_draw(c->rich,c->rich_ops,(const uint8_t *)d->text_selection->current,add(*d->box_x,5),add(*d->box_y,dy),add(*d->box_width,-20),calc,0);
}
void pharaoh_tooltip_draw_active_live(const PharaohActiveTooltipLive *c){
    const PharaohTooltipGoodsDrawing *d=c->drawing;
    switch(*c->kind){case 1:pharaoh_tooltip_draw_composed_text_box(c->composed);return;case 2:pharaoh_tooltip_draw_senate(c->senate);return;case 3:pharaoh_tooltip_draw_luxury_goods(c->luxury);return;case 4:pharaoh_tooltip_draw_walker_goods(c->walker);return;default:break;}
    c->rich->link_font=*c->small_font;c->rich->normal_font=*c->small_font;
    *d->box_width=200;c->rich->scroll_position=0;c->rich->viewport_lines=30;
    *d->draw_color=*d->pixel_mode==PHARAOH_SPRITE_PIXEL_MODE_RGB565?0x3922:0x1c82;
    c->rich->color=*d->draw_color;
    int32_t resource=0,index=0;uint8_t bought=0;
    switch(*c->window){
    case 0x14:index=add(*c->selected_object,-1);resource=pharaoh_empire_trade_tooltip_resource(c->trade,&bought);break;
    case 0x15:index=*c->editor_object;resource=pharaoh_editor_trade_prices_tooltip_resource(c->trade,c->sold_rows,c->trade_rows,&bought);break;
    case 0x4e:bought=1;resource=pharaoh_briefing_trade_tooltip_resource(c->briefing,*c->origin_x,*c->origin_y,*d->mouse_x,*d->mouse_y);break;
    default:break;
    }
    if(resource){if(resource==ResourceLuxuryGoods)resource=bought?0x26:c->resource_text[c->hit_objects[index].reserved_18[1]].text;
        pharaoh_text_select(d->text_selection,0x17,resource);}
    else pharaoh_text_select(d->text_selection,0x44,*c->text_id);
    rich_draw(c,5,1);
    int32_t h=(int32_t)(((uint32_t)c->rich->line_count<<4)+10u);*d->box_height=h;
    if(c->rich->line_count>2){*d->box_width=300;c->rich->scroll_position=0;c->rich->viewport_lines=30;
        pharaoh_text_select(d->text_selection,0x44,*c->text_id);rich_draw(c,5,1);
        h=(int32_t)(((uint32_t)c->rich->line_count<<4)+10u);*d->box_height=h;}
    int32_t w=*d->box_width,mx=*c->hit_mouse_x,my=*c->hit_mouse_y;
    int left=mx<add(add(*c->origin_x,w),100),above=my<add(*c->origin_y,200);
    uint8_t window=*c->window;int32_t x,y;
    x=left?add(mx,window==WindowAdvisors?50:20):(int32_t)((uint32_t)mx-(uint32_t)w-20u);*d->box_x=x;
    if(window==WindowAdvisors){y=add(*c->origin_y,432);if(my<y){int32_t mode=*c->empire_mode;y=add(my,mode==1?-74:mode==6?-54:mode==7?-58:-64);}}
    else if(window==WindowDonate)y=add(my,-52);
    else if(window==WindowLaborPriority){y=add(my,above?40:-72);*d->box_y=y;x=(int32_t)((uint32_t)mx-(uint32_t)(w/2)-10u);*d->box_x=x;}
    else y=add(my,above?40:-62);
    if(window!=WindowLaborPriority)*d->box_y=y;
    int32_t mode=*d->pixel_mode,fill=mode==PHARAOH_SPRITE_PIXEL_MODE_RGB565?0xbb88:0x5dc8;
    pharaoh_graphics_draw_rect(d->graphics,x,y,add(w,20),h,mode==PHARAOH_SPRITE_PIXEL_MODE_RGB565?0x58a0:0x2c40);
    pharaoh_graphics_fill_rect(d->graphics,add(*d->box_x,1),add(*d->box_y,1),add(*d->box_width,18),add(*d->box_height,-2),fill);
    rich_draw(c,7,0);
}

const PharaohTooltipResourcePairLive pharaoh_empire_luxury_goods_text[65]={
    {38,11},{38,14},{40,9},{38,11},{38,11},{38,9},{38,15},{42,11},
    {38,14},{44,11},{38,14},{46,1},{48,14},{50,16},{46,9},{38,11},
    {38,11},{38,9},{44,11},{38,11},{38,16},{46,11},{38,9},{44,14},
    {42,11},{38,0},{48,5},{40,11},{38,11},{38,11},{38,4},{40,11},
    {38,11},{38,11},{38,11},{38,2},{46,12},{42,11},{38,11},{38,11},
    {38,11},{38,3},{38,14},{44,11},{46,9},{42,11},{52,11},{38,11},
    {52,9},{38,10},{46,11},{38,11},{52,11},{40,15},{46,11},{38,9},
    {38,4},{48,4},{40,11},{38,11},{38,14},{44,11},{38,11},{38,4},
    {40,4}};
