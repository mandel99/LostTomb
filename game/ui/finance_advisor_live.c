#include "pharaoh/ui/finance_advisor_live.h"
/* 0052A250: finance advisor. Native callbacks may update window globals;
 * read them again on each draw, rather than snapshotting the entire panel. */
static uint32_t rd(const PharaohFinanceAdvisorLive *c, unsigned off)
{
    const uint8_t *p=c->players[*c->current_player].bytes+off;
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
static const struct {uint16_t entry,y,left,right;} rows[]={
    {8,0x8c,0x2c50,0x2c4c},{9,0x9b,0x2c68,0x2c64},
    {0x14,0xaa,0x4454,0x4458},{0x18,0xb9,0x47ac,0x47b0},
    {0xa,0xcb,0x2ca4,0x2ca8},{0xb,0xe3,0x2c70,0x2c6c},
    {0xc,0xf2,0x2c1c,0x2c18},{0xd,0x101,0x2c88,0x2c8c},
    {0xe,0x110,0x2c78,0x2c7c},{0xf,0x11f,0x2c90,0x2c94},
    {0x10,0x12e,0x2c80,0x2c84},{0x15,0x13d,0x44e4,0x44e0},
    {0x16,0x14c,0x4754,0x4758},{0x11,0x15e,0x2cac,0x2cb0},
    {0x12,0x175,0x2cb4,0x2cb8},{0x13,0x18c,0x2cbc,0x2cc0}
};
void pharaoh_finance_advisor_draw_live(PharaohFinanceAdvisorLive *c)
{
    int32_t tax=*c->tax_rate;
    if ((uint16_t)rd(c,0x4478)!=0 && c->building_group_index(c->user_data,(int32_t)rd(c,0x472c))==1) {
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
    if((int32_t)rd(c,0xc)<0) {
        text(c,3,0x46,0x35,PHARAOH_FONT_HIGHLIGHT);
        amount(c,(int32_t)(0u-rd(c,0xc)),add(0x48,*c->g.text_width),0x35,PHARAOH_FONT_HIGHLIGHT);
    } else {
        text(c,2,0x46,0x35,PHARAOH_FONT_HEADING);
        amount(c,(int32_t)rd(c,0xc),add(0x48,*c->g.text_width),0x35,PHARAOH_FONT_HEADING);
    }
    text(c,1,0x46,0x4c,PHARAOH_FONT_HEADING);
    *c->g.text_width=0;
    number(c,(int32_t)rd(c,8),c->suffix_5e03fc,0xf0,0x4c,PHARAOH_FONT_HEADING);
    text(c,4,add(0xf0,*c->g.text_width),0x4c,PHARAOH_FONT_HEADING);
    amount(c,(int32_t)rd(c,0x45ec),add(0xf0,*c->g.text_width),0x4c,PHARAOH_FONT_HEADING);
    *c->g.text_width=0;
    number(c,(int32_t)rd(c,0x2c38),c->suffix_5e03fc,0x46,0x62,PHARAOH_FONT_HEADING);
    text(c,5,add(0x46,*c->g.text_width),0x62,PHARAOH_FONT_HEADING);
    *c->g.text_width=0;
    number(c,(int32_t)(rd(c,0x2c48)+rd(c,0x2c44)),c->suffix_5f89d8,0x16d,0x62,PHARAOH_FONT_HEADING);
    text(c,0x17,add(0x16d,*c->g.text_width),0x62,PHARAOH_FONT_HEADING);
    text(c,6,0x10e,0x7d,PHARAOH_FONT_NORMAL);
    text(c,7,0x190,0x7d,PHARAOH_FONT_NORMAL);
    for(unsigned i=0;i<sizeof rows/sizeof rows[0];++i) {
        if(i==4) lines(c,0xc6);
        if(i==13) lines(c,0x159);
        if(rows[i].entry==0xe) *c->g.text_width=0;
        text(c,rows[i].entry,0x50,rows[i].y,PHARAOH_FONT_NORMAL);
        if(rows[i].entry==0xe)
            number(c,tax,c->suffix_5e03fc,add(0x50,*c->g.text_width),rows[i].y,PHARAOH_FONT_NORMAL);
        number(c,(int32_t)rd(c,rows[i].left),c->suffix_57c048,0x122,rows[i].y,PHARAOH_FONT_NORMAL);
        number(c,(int32_t)rd(c,rows[i].right),c->suffix_57c048,0x1ae,rows[i].y,PHARAOH_FONT_NORMAL);
    }
}
