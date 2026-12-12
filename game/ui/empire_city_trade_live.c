#include "pharaoh/ui/empire_city_trade_live.h"
#include "pharaoh/ui/empire_hit_testing.h"
#include "pharaoh/core/static_objects.h"
#include <stddef.h>
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/commerce/empire_queries.h"

_Static_assert(sizeof(PharaohEmpireCityRecord)==0x6a &&
    offsetof(PharaohEmpireCityRecord,kind)==2 &&
    offsetof(PharaohEmpireCityRecord,route_id)==4 &&
    offsetof(PharaohEmpireCityRecord,is_open)==5 &&
    offsetof(PharaohEmpireCityRecord,cost_to_open)==0x4e,"native empire city");
_Static_assert(sizeof(PharaohEmpireTradeAmounts)==0x90 &&
    sizeof(PharaohEmpireRouteRecord)==0x144 &&
    offsetof(PharaohEmpireRouteRecord,kind)==0x140,"native trade tables");

static int32_t add(int32_t a,int32_t b) { return (int32_t)((uint32_t)a+(uint32_t)b); }
static int32_t mul100(int32_t a) { return (int32_t)((uint32_t)a*100u); }
static const PharaohEmpireCityRecord *city(const PharaohEmpireCityTradeLive *c)
{ return &c->cities[*c->selected_city]; }
static const PharaohScenarioPlayerRuntime *ra_fields(const PharaohEmpireCityTradeLive *c)
{ return (const PharaohScenarioPlayerRuntime *)(const void *)c->players+*c->current_player; }
static int32_t adjusted_limit(const PharaohEmpireCityTradeLive *c,int32_t r)
{
    const PharaohScenarioPlayerRuntime *ra=ra_fields(c);
    return pharaoh_gods_ra_adjust_value(c->limits[city(c)->route_id].resource[r],
        ra->ra_trade_bonus_months,ra->ra_trade_penalty_months,ra->ra_trade_minor_penalty_months);
}
static bool has_limit(const PharaohEmpireCityTradeLive *c,int32_t r)
{
    const PharaohScenarioPlayerRuntime *ra=ra_fields(c);
    return pharaoh_empire_city_has_trade_limit(c->cities,c->limits,*c->selected_city,r,
        ra->ra_trade_bonus_months,ra->ra_trade_penalty_months,ra->ra_trade_minor_penalty_months);
}
static bool shown(const PharaohEmpireCityTradeLive *c,int32_t object,int32_t r,bool buying)
{
    uint32_t v=buying?pharaoh_empire_object_city_buys_resource(c->objects,object,(uint32_t)r):
        pharaoh_empire_object_city_sells_resource(c->objects,object,(uint32_t)r);
    return v!=0 && has_limit(c,r);
}
static bool sold_and_bought(const PharaohEmpireCityTradeLive *c,int32_t object,int32_t r)
{
    const PharaohScenarioPlayerRuntime *ra=ra_fields(c);
    PharaohEmpireTradeTooltipView view={0};
    view.objects=c->objects; view.cities=c->cities; view.route_limits=c->limits;
    view.selected_object=*c->selected_object; view.selected_city=*c->selected_city;
    view.ra_bonus=ra->ra_trade_bonus_months; view.ra_penalty=ra->ra_trade_penalty_months;
    view.ra_minor_penalty=ra->ra_trade_minor_penalty_months; view.text_width=c->text_width;
    return pharaoh_empire_object_resource_sold_and_bought(&view,object,r)!=0;
}
static void text(const PharaohEmpireCityTradeLive *c,int32_t entry,int32_t x,int32_t y,bool small)
{
    c->draw->text(c->draw->user_data,47,entry,x,y,small?*c->font_small:*c->font_black,
        0,*c->origin_x,*c->origin_y);
}
static void number(const PharaohEmpireCityTradeLive *c,int32_t value,int32_t x,int32_t y)
{
    c->draw->number(c->draw->user_data,value,'@',c->number_suffix,x,y,*c->font_small,
        0,*c->origin_x,*c->origin_y);
}
static void image(const PharaohEmpireCityTradeLive *c,int32_t id,int32_t x,int32_t y)
{ c->draw->image(c->draw->user_data,id,x,y); }
static void inset(const PharaohEmpireCityTradeLive *c,int32_t x,int32_t y)
{ c->draw->inset(c->draw->user_data,x,y,19,17); }
static void arrow(const PharaohEmpireCityTradeLive *c,int32_t limit,int32_t x,int32_t y)
{
    if(limit>0) image(c,add(*c->arrow_images,limit>25?2:limit>15?1:0),x,y);
}
/* Both native selector tables (52E5F0 / 52E604) agree. Zero chooses
 * unscaled, one chooses the secondary resource checks. Resource 36 is
 * explicitly unscaled in the native fallback but the loop ends at 35. */
static bool scaled(int32_t r)
{
    switch(r) {
        case 10: case 24: case 25: case 26: case 28: case 30: case 35: case 36:
            return false;
        default: return true;
    }
}
static void closed_row(const PharaohEmpireCityTradeLive *c,int32_t object,
    int32_t x,int32_t y,bool buying)
{
    text(c,buying?4:5,add(x,50),add(y,buying?53:33),false);
    *c->text_width=0;
    for(int32_t r=1;r<36;++r) {
        if(!shown(c,object,r,buying)) continue;
        int32_t limit=adjusted_limit(c,r);
        int32_t row=add(y,buying?50:28);
        int32_t icon_y=add(row,buying?0:1);
        inset(c,add(add(x,100),*c->text_width),row);
        image(c,add(*c->resource_images,r),add(add(x,101),*c->text_width),icon_y);
        arrow(c,limit,add(add(x,113),*c->text_width),icon_y);
        *c->text_width=add(*c->text_width,32);
    }
}
static void open_row(const PharaohEmpireCityTradeLive *c,int32_t object,
    int32_t x,int32_t y,bool buying)
{
    text(c,buying?10:11,add(x,buying?380:30),y,false);
    int32_t column=0,row_y=add(y,15);
    for(int32_t r=1;r<36;++r) {
        if(!shown(c,object,r,buying)) continue;
        int32_t cx=add(x,column*135+(buying?280:0));
        int32_t limit=adjusted_limit(c,r);
        inset(c,cx,add(row_y,buying?0:1));
        image(c,add(*c->resource_images,r),add(cx,1),add(row_y,buying?1:2));
        arrow(c,limit,add(cx,13),row_y);
        /* Native re-reads city/route after the image callbacks. */
        int32_t traded=c->traded[city(c)->route_id].resource[r];
        if(traded>limit) limit=traded;
        if(scaled(r)) { traded=mul100(traded); limit=mul100(limit); }
        if(buying || !sold_and_bought(c,object,r)) {
            *c->text_width=0;
            int32_t ny=add(row_y,8);
            number(c,traded,add(cx,18),ny);
            text(c,12,add(add(cx,16),*c->text_width),ny,true);
            number(c,limit,add(add(cx,10),*c->text_width),ny);
        }
        if(++column==2) { column=0; row_y=add(row_y,20); }
    }
}
void pharaoh_empire_window_draw_city_trade_live(const PharaohEmpireCityTradeLive *c)
{
    int32_t object=add(*c->selected_object,-1);
    uint8_t kind=city(c)->kind;
    if(kind!=1 && kind!=3 && kind!=5) {
        int32_t entry=kind==0?1:kind==2?19:kind==4?13:0;
        c->draw->centered(c->draw->user_data,47,entry,
            add(*c->screen_width,-240)/2,add(*c->screen_height,-46),240,
            *c->font_black,0,*c->origin_x,*c->origin_y);
        return;
    }
    int32_t x=add(*c->screen_width,-500)/2;
    int32_t y=add(*c->screen_height,-108);
    if(city(c)->is_open==0) {
        *c->text_width=0;
        closed_row(c,object,x,y,false);
        closed_row(c,object,x,y,true);
        c->draw->border(c->draw->user_data,0,add(x,50),add(y,68),400,20,
            *c->focus_secondary!=0,*c->origin_x,*c->origin_y);
        c->draw->amount(c->draw->user_data,8,0,city(c)->cost_to_open,
            add(x,60),add(y,73),*c->font_black,0);
        uint8_t route=city(c)->route_id;
        if(route<50) text(c,c->routes[route].kind==EmpireRouteLand?6:7,
            add(add(x,60),*c->text_width),add(y,73),false);
        return;
    }
    open_row(c,object,x,y,false);
    c->draw->line(c->draw->user_data,add(x,240),add(y,15),add(x,240),add(y,90),0);
    open_row(c,object,x,y,true);
}
