#include "pharaoh/ui/panel_extensions.h"
static int32_t pharaoh_nv_i32(const uint8_t *p, size_t o) { uint32_t v=0; for(unsigned i=0;i<4;i++) v|=(uint32_t)p[o+i]<<(i*8); return (int32_t)v; }
static int16_t pharaoh_nv_i16(const uint8_t *p, size_t o) { return (int16_t)((uint16_t)p[o]|((uint16_t)p[o+1]<<8)); }

#define ADD(a,b) ((int32_t)((uint32_t)(a)+(uint32_t)(b)))
#define MUL(a,b) ((int32_t)((uint32_t)(a)*(uint32_t)(b)))
#define X(n) ADD(*c->panel_x,(n))
#define Y(n) ADD(*c->panel_y,(n))
#define OX (*c->origin_x)
#define OY (*c->origin_y)
#define N (*c->font_normal)
#define T (*c->font_title)
#define FONT_WHITE (*c->font_white)
#define A (*c->font_alt)
static const PharaohBitmapFont *font(const PharaohPanelExtensions *c,int32_t id)
{ return c->resolve_font(c->font_context,id); }
static void centered(const PharaohPanelExtensions *c,int32_t g,int32_t e,int32_t x,int32_t y,int32_t w,int32_t f)
{ pharaoh_ui_text_draw_centered_language(c->text,font(c,f),g,e,x,y,w,f,0,OX,OY); }
static void language(const PharaohPanelExtensions *c,int32_t g,int32_t e,int32_t x,int32_t y,int32_t f)
{ pharaoh_ui_text_draw_language(c->text,font(c,f),g,e,x,y,f,0,OX,OY); }
static void border(const PharaohPanelExtensions *c,int32_t style,int32_t x,int32_t y,int32_t w,int32_t h,int32_t selected)
{ pharaoh_info_layout_draw_border(c->layout,style,x,y,w,h,selected,OX,OY); }
static void inner(const PharaohPanelExtensions *c,int32_t x,int32_t y,int32_t w,int32_t h)
{ pharaoh_info_layout_draw_inner_panel(c->layout,x,y,w,h,OX,OY); }
static void number_centered(const PharaohPanelExtensions *c,int32_t value,int32_t x,int32_t y,int32_t w,int32_t f)
{
    PharaohBitmapTextCenteredNativeContext draw=*c->number_draw;
    draw.font=font(c,f);
    pharaoh_bitmap_text_draw_number_centered_native(&draw,c->number_scratch,value,0x40,c->number_suffix,x,y,w,f,0);
}
static void number(const PharaohPanelExtensions *c,int32_t value,const char *suffix,int32_t x,int32_t y,int32_t f)
{ pharaoh_ui_text_draw_number(c->text,font(c,f),value,0x40,suffix,x,y,f,0,OX,OY); }
static const uint8_t *player(const PharaohPanelExtensions *c)
{ return c->players+(size_t)(uint32_t)*c->current_player*0x49d8u; }
/* 0x005253C0 */
void pharaoh_ui_finance_amount_buttons(const PharaohPanelExtensions *c)
{
    for(int32_t i=0;i<5;i++) border(c,0,X(0x80+i*0x50),Y(0xd8),0x40,0x14,*c->focused==i+3);
    border(c,0,X(0x150),Y(0x11b),0xa0,0x14,*c->focused==1);
    border(c,0,X(0x90),Y(0x11b),0xa0,0x14,*c->focused==2);
}
/* 0x005255A0 */
void pharaoh_ui_finance_value_panel(const PharaohPanelExtensions *c)
{
    pharaoh_panel_frame_draw_native(c->panel,X(0x60),Y(0x90),0x1e,0xf);
    pharaoh_image_draw(c->image,ADD(*c->icon_base,0x15),X(0x80),Y(0xa0));
    centered(c,0x34,0x45,X(0x80),Y(0xa0),0x1b0,T);
    inner(c,X(0x70),Y(0xd0),0x1c,5);
    *c->text_width=0;
    language(c,0x34,0x32,X(0x90),Y(0x130),N);
    int32_t f=N;
    pharaoh_info_text_draw_amount(c->text,font(c,f),c->amount_suffix,8,4,pharaoh_nv_i32(player(c),0x455c),ADD(X(0x90),*c->text_width),Y(0x130),f,0);
    centered(c,0xd,4,X(400),Y(0x155),0xa0,N);
}
/* 0x00525720: three gift rows (player +0x4574/78/7C costs, +0x4568/6C/70 names),
   the selected gift label and the two buttons. Only the first row has the
   "cannot afford" text; rows 2 and 3 are skipped silently. */
void pharaoh_ui_finance_gift_buttons(const PharaohPanelExtensions *c)
{
    const int32_t savings=pharaoh_nv_i32(player(c),0x4450);
    for(int32_t i=0;i<3;i++) {
        const int32_t y=Y(0xda+i*0x14),cost=pharaoh_nv_i32(player(c),0x4574+4*i);
        if(cost>savings) {
            if(i==0) pharaoh_info_ui_draw_multiline(c->layout,c->wrapped,font(c,FONT_WHITE),0x34,0x46,
                X(0xa0),Y(0xe0),0x160,FONT_WHITE,0,OX,OY);
            continue;
        }
        language(c,0x34,0x3f+i,X(0x80),y,FONT_WHITE);
        const int32_t f=*c->focused==i+1?*c->font_selected:FONT_WHITE;
        *c->text_width=0;
        language(c,0x34,ADD(pharaoh_nv_i32(player(c),0x4568+4*i),0x33+4*i),X(0xe0),y,f);
        number(c,pharaoh_nv_i32(player(c),0x4574+4*i),c->money_suffix,ADD(X(0xe0),*c->text_width),y,f);
    }
    if(pharaoh_nv_i32(player(c),0x4574)<=pharaoh_nv_i32(player(c),0x4450)) {
        centered(c,0x34,ADD(pharaoh_nv_i32(player(c),0x4558),0x42),X(0x80),Y(0x155),0xf0,N);
        border(c,1,X(0x80),Y(0x150),0xf0,0x14,*c->focused==4);
    }
    border(c,1,X(0x190),Y(0x150),0xa0,0x14,*c->focused==5);
}
/* 0x005250F0 */
void pharaoh_ui_finance_amount_panel(const PharaohPanelExtensions *c)
{
    static const int32_t amounts[]={0,500,2000,5000};
    pharaoh_panel_frame_draw_native(c->panel,X(0x40),Y(0xa0),0x20,10);
    pharaoh_image_draw(c->image,ADD(*c->icon_base,0x15),X(0x60),Y(0xb0));
    centered(c,0x34,0x10,X(0x50),Y(0xb0),0x1f0,T);
    inner(c,X(0x70),Y(0xd0),0x1a,4);
    for(int32_t i=0;i<4;i++) number_centered(c,amounts[i],X(0x7c+0x50*i),Y(0xdd),0x40,FONT_WHITE);
    centered(c,0x34,0x13,X(0x1bc),Y(0xdd),0x40,FONT_WHITE);
    language(c,0x34,0x11,X(0x80),Y(0xf8),FONT_WHITE);
    number(c,pharaoh_nv_i32(player(c),0x445c),c->number_suffix,X(0x13c),Y(0xf8),FONT_WHITE);
    centered(c,0xd,4,X(0x150),Y(0x120),0xa0,N);
    centered(c,0x34,0x12,X(0x90),Y(0x120),0xa0,N);
}
/* 0x00524E20 */
void pharaoh_ui_finance_rates_panel(const PharaohPanelExtensions *c)
{
    pharaoh_panel_frame_draw_native(c->panel,X(0x80),Y(0x20),0x18,0x19);
    pharaoh_image_draw(c->image,ADD(*c->icon_base,0x15),X(0x90),Y(0x30));
    centered(c,0x34,0xf,X(0x90),Y(0x30),0x170,T);
    inner(c,X(0x90),Y(0x50),0x16,0xf);
    for(int32_t i=0;i<11;i++) {
        *c->text_width=0;
        int32_t f=*c->focused==i+2?*c->font_selected:FONT_WHITE;
        language(c,0x34,i+4,X(0xb0),Y(0x5a+i*0x14),f);
        number(c,c->rate_values[i],c->rate_suffix,ADD(X(0xb0),*c->text_width),Y(0x5a+i*0x14),f);
    }
    const uint8_t *p=player(c);
    int32_t entry=pharaoh_nv_i32(p,0x44d4)>0?0x4d:pharaoh_nv_i32(p,0x2c9c)>pharaoh_nv_i32(p,0x444c)?0x47:0x4c;
    int32_t f=N;
    pharaoh_info_ui_draw_multiline(c->layout,c->wrapped,font(c,f),0x34,entry,X(0x98),Y(0x150),0x150,f,0,OX,OY);
    border(c,0,X(0xf0),Y(0x18b),0xa0,0x14,*c->focused==1);
    centered(c,0xd,4,X(0xb0),Y(400),0x120,N);
}
/* 0x005208F0 */
void pharaoh_ui_build_menu_labels(const PharaohPanelExtensions *c)
{
    int32_t anchor=*c->popup_right;
    if(*c->popup_side==1) anchor=*c->popup_left;
    int32_t x=ADD(anchor,-0xaa);
    for(int32_t i=0;i<10;i++) {
        int32_t type=*c->focused==i+1?1:2;
        if(*c->submenu>0) type=2;
        pharaoh_city_label_draw_animated_ui(c->popup,6,x,ADD(*c->popup_y,i*24+0x22),10,1,type,OX,OY);
        centered(c,0xe,c->popup_labels[i],x,ADD(*c->popup_y,i*24+0x25),0xa0,N);
    }
    if(*c->submenu<=0) return;
    pharaoh_image_draw(c->image,*c->submenu_arrow,ADD(anchor,-0xb9),ADD(ADD(*c->popup_y,0x28),MUL(*c->submenu_row,24)));
    x=ADD(anchor,-0x15c);
    for(int32_t i=0;i<*c->submenu_count;i++) {
        pharaoh_city_label_draw_animated_ui(c->popup,6,x,ADD(ADD(*c->popup_y,0x22),MUL(ADD(*c->submenu_row,i),24)),10,1,*c->submenu_focus==i+1?1:2,OX,OY);
        centered(c,0xe,c->submenu_labels[ADD(i,MUL(*c->submenu,30))],x,ADD(ADD(*c->popup_y,0x25),MUL(ADD(*c->submenu_row,i),24)),0xa0,N);
    }
}
/* 0x00534320: ASM returns trade amount, not the horizontal offset, for label selection. */
void pharaoh_ui_empire_trade_resource_panel(const PharaohPanelExtensions *c)
{
    int32_t x=ADD(OX,0x10),y=ADD(OY,0x20);
    pharaoh_panel_frame_draw_native(c->panel,x,y,0x1e,0xe);
    centered(c,0x2c,0x53,x,ADD(y,0x10),0x1e0,T);
    for(int32_t i=0;i<16;i++) {
        int32_t resource=c->trade_resources[i];
        if(resource<0) continue;
        int32_t amount=pharaoh_empire_object_trade_amount(c->empire_objects,*c->trade_object,resource);
        int32_t selected=*c->focused==i+1;
        int32_t dx=i*50-(i>=8?400:0),dy=i>=8?0x78:0x3c;
        pharaoh_image_draw(c->image,ADD(*c->icon_base,resource),ADD(x,dx+0x28),ADD(y,dy));
        border(c,0,ADD(x,dx+0x19),ADD(y,dy+0x1e),0x32,0x16,selected);
        if(amount!=0) centered(c,0x2c,amount+0x54,ADD(x,dx+0x19),ADD(y,dy+0x24),0x32,N);
    }
    centered(c,0xd,1,x,ADD(y,0xc4),0x1e0,N);
}
/* 0x005305E0 */
void pharaoh_ui_editor_signed_value_panel(const PharaohPanelExtensions *c)
{
    int32_t x=ADD(OX,0x80),y=ADD(OY,0x2c);
    pharaoh_panel_frame_draw_native(c->panel,x,y,0x14,10);
    *c->text_width=0;
    centered(c,0x2c,0xd,ADD(x,10),ADD(y,12),0x140,T);
    centered(c,0xd,3,x,ADD(y,0x86),0x140,N);
    border(c,1,ADD(x,0x1e),ADD(y,0x38),100,0x1e,*c->focused==1);
    language(c,0x14,*c->scenario_value>=0,ADD(x,0x28),ADD(y,0x3c),T);
    border(c,1,ADD(x,0x96),ADD(y,0x38),0x78,0x1e,*c->focused==2);
    int32_t value=*c->scenario_value;
    number_centered(c,value<0?-value:value,ADD(x,0x96),ADD(y,0x3c),0x78,T);
}
/* 0x00530780 */
void pharaoh_ui_editor_three_values_panel(const PharaohPanelExtensions *c)
{
    static const int32_t divisor[]={15,30,20}, label[]={0xb3,0xbc,0xc0}, base[]={0xaa,0xbb,0xc1};
    int32_t x=OX,y=ADD(OY,0x50);
    pharaoh_panel_frame_draw_native(c->panel,x,y,0x1e,0x12);
    centered(c,0x2c,0xb2,x,ADD(y,0x14),0x1e0,T);
    centered(c,0xd,3,x,ADD(y,0xe8),0x1e0,N);
    for(int32_t i=0;i<3;i++) {
        const uint8_t *raw=c->editor_rects+i*0x1c;
        const PharaohMenuRect *rect=(const PharaohMenuRect *)(const void *)raw;
        int32_t entry=ADD(*c->editor_values[i]/divisor[i],base[i]);
        language(c,0x2c,label[i],ADD(x,0x3c),ADD(y,pharaoh_nv_i16(raw,2)+8),A);
        int32_t f=N;
        pharaoh_ui_text_draw_centered_in_rect(c->text,font(c,f),0x2c,entry,(const int16_t *)(const void *)rect,f,0,0,0x58,OX,OY);
        pharaoh_menu_draw_border_rect(c->menu,1,rect,*c->focused==i+1,0,0x50);
    }
}
