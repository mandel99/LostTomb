#include "pharaoh/ui/finance_advisor_live.h"

#include <stddef.h>
/* 0052A250: finance advisor. Native callbacks may update window globals;
 * read them again on each draw, rather than snapshotting the entire panel. */
static const PharaohScenarioPlayerRuntime *player(const PharaohFinanceAdvisorLive *c)
{
    return &c->players[*c->current_player].player;
}
static uint32_t rd(const PharaohFinanceAdvisorLive *c, unsigned off)
{
    const uint8_t *p=(const uint8_t *)(const void *)player(c)+off;
    return (uint32_t)p[0] | ((uint32_t)p[1]<<8) |
           ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24);
}
static int32_t add(int32_t a, int32_t b) { return (int32_t)((uint32_t)a+(uint32_t)b); }
static int32_t px(const PharaohFinanceAdvisorLive *c,int32_t x) { return add(*c->g.panel_x,x); }
static int32_t py(const PharaohFinanceAdvisorLive *c,int32_t y) { return add(*c->g.panel_y,y); }
static void text(PharaohFinanceAdvisorLive *c,int entry,int x,int y,int font)
{
    c->draw->text(c->draw->user_data,0x3c,entry,px(c,x),py(c,y),c->g.fonts[font],0,
                  *c->g.origin_x,*c->g.origin_y);
}
static void number(PharaohFinanceAdvisorLive *c,int32_t value,const char *suffix,int x,int y,int font)
{
    c->draw->number(c->draw->user_data,value,'@',suffix,px(c,x),py(c,y),c->g.fonts[font],0,
                    *c->g.origin_x,*c->g.origin_y);
}
static void amount(PharaohFinanceAdvisorLive *c,int32_t value,int x,int y,int font)
{
    c->amount(c->user_data,8,0,value,px(c,x),py(c,y),c->g.fonts[font],0);
}
static void lines(PharaohFinanceAdvisorLive *c,int y)
{
    c->draw->line(c->draw->user_data,px(c,0x118),py(c,y),px(c,0x15e),py(c,y),0);
    c->draw->line(c->draw->user_data,px(c,0x1a4),py(c,y),px(c,0x1ea),py(c,y),0);
}
/* Text entry, row y, and the previous-year and current-year fields. */
static const struct {uint16_t entry,y,left,right;} rows[]={
    {8,0x8c,offsetof(PharaohScenarioPlayerRuntime,taxes_previous_year),
        offsetof(PharaohScenarioPlayerRuntime,taxes_current_year)},
    {9,0x9b,offsetof(PharaohScenarioPlayerRuntime,trade_income_previous_year),
        offsetof(PharaohScenarioPlayerRuntime,trade_income_current_year)},
    {0x14,0xaa,offsetof(PharaohScenarioPlayerRuntime,carried_income_previous_year),
        offsetof(PharaohScenarioPlayerRuntime,carried_income_current_year)},
    {0x18,0xb9,offsetof(PharaohScenarioPlayerRuntime,gold_income_previous_year),
        offsetof(PharaohScenarioPlayerRuntime,gold_income_current_year)},
    {0xa,0xcb,offsetof(PharaohScenarioPlayerRuntime,income_previous_year),
        offsetof(PharaohScenarioPlayerRuntime,income_current_year)},
    {0xb,0xe3,offsetof(PharaohScenarioPlayerRuntime,trade_expense_previous_year),
        offsetof(PharaohScenarioPlayerRuntime,trade_expense_current_year)},
    {0xc,0xf2,offsetof(PharaohScenarioPlayerRuntime,wages_previous_year),
        offsetof(PharaohScenarioPlayerRuntime,wages_expense_current_year)},
    {0xd,0x101,offsetof(PharaohScenarioPlayerRuntime,construction_previous_year),
        offsetof(PharaohScenarioPlayerRuntime,construction_current_year)},
    {0xe,0x110,offsetof(PharaohScenarioPlayerRuntime,interest_previous_year),
        offsetof(PharaohScenarioPlayerRuntime,interest_expense_current_year)},
    {0xf,0x11f,offsetof(PharaohScenarioPlayerRuntime,salary_previous_year),
        offsetof(PharaohScenarioPlayerRuntime,salary_expense_current_year)},
    {0x10,0x12e,offsetof(PharaohScenarioPlayerRuntime,sundries_previous_year),
        offsetof(PharaohScenarioPlayerRuntime,sundries_current_year)},
    {0x15,0x13d,offsetof(PharaohScenarioPlayerRuntime,tribute_due),
        offsetof(PharaohScenarioPlayerRuntime,provisional_tribute)},
    {0x16,0x14c,offsetof(PharaohScenarioPlayerRuntime,special_expenses_previous_year),
        offsetof(PharaohScenarioPlayerRuntime,special_expenses_current_year)},
    {0x11,0x15e,offsetof(PharaohScenarioPlayerRuntime,expenses_previous_year),
        offsetof(PharaohScenarioPlayerRuntime,expenses_current_year)},
    {0x12,0x175,offsetof(PharaohScenarioPlayerRuntime,net_previous_year),
        offsetof(PharaohScenarioPlayerRuntime,net_current_year)},
    {0x13,0x18c,offsetof(PharaohScenarioPlayerRuntime,treasury_copy),
        offsetof(PharaohScenarioPlayerRuntime,balance_current_year)}
};
void pharaoh_finance_advisor_draw_live(PharaohFinanceAdvisorLive *c)
{
    int32_t tax=*c->tax_rate;
    const PharaohScenarioPlayerRuntime *const p=player(c);
    if ((uint16_t)p->temple_complex_enabled!=0 &&
        c->building_group_index(c->user_data,p->temple_complex_building_id)==1) {
        tax=add(tax,-5); if(tax<0) tax=0;
    }
    int32_t diff=(int32_t)(5u-(uint32_t)*c->g.open_ticks);
    int32_t x=*c->g.origin_x,y=*c->g.origin_y;
    *c->g.panel_x=x; *c->g.panel_y=y;
    *c->g.panel_width=40; *c->g.panel_height=27;
    if(diff>=5) return;
    if(diff>0) {
        c->draw->rect(c->draw->user_data,add(x,diff*16),add(y,diff*8),(40-2*diff)*16,(27-2*diff)*16,0);
        return;
    }
    c->draw->panel(c->draw->user_data,x,y,40,27);
    c->draw->sprite(c->draw->user_data,add(*c->advisor_image_base,10),px(c,10),py(c,10));
    text(c,0,0x3c,0xc,PHARAOH_FONT_TITLE);
    c->draw->inner_panel(c->draw->user_data,px(c,0x40),py(c,0x30),34,4,*c->g.origin_x,*c->g.origin_y);
    c->separator(c->user_data,px(c,0x40),py(c,0x68),34);
    *c->g.text_width=0;
    if(player(c)->treasury<0) {
        text(c,3,0x46,0x35,PHARAOH_FONT_HIGHLIGHT);
        amount(c,(int32_t)(0u-(uint32_t)player(c)->treasury),add(0x48,*c->g.text_width),0x35,PHARAOH_FONT_HIGHLIGHT);
    } else {
        text(c,2,0x46,0x35,PHARAOH_FONT_HEADING);
        amount(c,player(c)->treasury,add(0x48,*c->g.text_width),0x35,PHARAOH_FONT_HEADING);
    }
    text(c,1,0x46,0x4c,PHARAOH_FONT_HEADING);
    *c->g.text_width=0;
    number(c,player(c)->tax_rate,c->percent_text,0xf0,0x4c,PHARAOH_FONT_HEADING);
    text(c,4,add(0xf0,*c->g.text_width),0x4c,PHARAOH_FONT_HEADING);
    amount(c,(int32_t)player(c)->tax_forecast,add(0xf0,*c->g.text_width),0x4c,PHARAOH_FONT_HEADING);
    *c->g.text_width=0;
    number(c,(int32_t)player(c)->tax_coverage[2],c->percent_text,0x46,0x62,PHARAOH_FONT_HEADING);
    text(c,5,add(0x46,*c->g.text_width),0x62,PHARAOH_FONT_HEADING);
    *c->g.text_width=0;
    number(c,(int32_t)(player(c)->taxes_uncollected[1]+player(c)->taxes_uncollected[0]),
        c->deben_short_text,0x16d,0x62,PHARAOH_FONT_HEADING);
    text(c,0x17,add(0x16d,*c->g.text_width),0x62,PHARAOH_FONT_HEADING);
    text(c,6,0x10e,0x7d,PHARAOH_FONT_NORMAL);
    text(c,7,0x190,0x7d,PHARAOH_FONT_NORMAL);
    for(unsigned i=0;i<sizeof rows/sizeof rows[0];++i) {
        if(i==4) lines(c,0xc6);
        if(i==13) lines(c,0x159);
        if(rows[i].entry==0xe) *c->g.text_width=0;
        text(c,rows[i].entry,0x50,rows[i].y,PHARAOH_FONT_NORMAL);
        if(rows[i].entry==0xe)
            number(c,tax,c->percent_text,add(0x50,*c->g.text_width),rows[i].y,PHARAOH_FONT_NORMAL);
        number(c,(int32_t)rd(c,rows[i].left),c->space_text,0x122,rows[i].y,PHARAOH_FONT_NORMAL);
        number(c,(int32_t)rd(c,rows[i].right),c->space_text,0x1ae,rows[i].y,PHARAOH_FONT_NORMAL);
    }
}
