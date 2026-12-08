#include "pharaoh/ui/file_menu_draw_live.h"
#include "pharaoh/runtime/file_extension_operations.h"
#include <stddef.h>
static int32_t add(int32_t a,int32_t b) {return (int32_t)((uint32_t)a+(uint32_t)b);}
void pharaoh_ui_editor_tool_labels_live(const PharaohFileMenuDrawContext *c) {
    static const int32_t entries[]={0,1,2,3,0xa6,0xa7,0xdf,7};
    static const int32_t selected[]={1,2,3,4,0xe,0xf};
    int32_t height=*c->screen_height;
    for(int i=0;i<8;i++) {
        uint16_t color=(i<6 && *c->editor_tool==selected[i])?0xf800:0;
        c->centered(c->user_data,0x2c,entries[i],i<4?15:119,add(height,-84+(i%4)*20),100,*c->normal_font,color,*c->origin_x,*c->origin_y);
    }
}
static void inner(const PharaohFileMenuDrawContext *c,int32_t dx,int32_t dy,int32_t w,int32_t h) {
    int32_t x=*c->origin_x,y=*c->origin_y;
    c->inner_panel(c->user_data,add(x,dx),add(y,dy),w,h,x,y);
}
static void file_list(const PharaohFileMenuDrawContext *c,int strip_extension) {
    char path[260];
    int32_t x=*c->origin_x,y=*c->origin_y,entry;
    uint16_t color=0xffff;
    *c->redraw=1;
    c->panel(c->user_data,add(x,0x80),add(y,0x28),0x18,0x15);
    inner(c,0x90,0x50,0x14,2); inner(c,0x90,0x78,0x14,0xd);
    if(!strip_extension) {
        inner(c,0x1d3,0x90,2,10);
        if(*c->notice_ticks) { --*c->notice_ticks; color=0xf800; entry=2; }
        else {entry=*c->file_mode; if(entry==2) entry=6;}
    } else entry=(int32_t)*c->file_mode+3;
    x=*c->origin_x; y=*c->origin_y;
    c->centered(c->user_data,0x2b,entry,add(x,strip_extension?0x80:0xa0),add(y,0x32),0x130,*c->title_font,color,x,y);
    x=*c->origin_x; y=*c->origin_y;
    c->language(c->user_data,0x2b,5,add(x,0xe0),add(y,0x156),*c->normal_font,0xf800,x,y);
    int32_t count=*c->file_count;
    if(count>12) count=12;
    for(int32_t row=1;row<=count;row++) {
        int32_t font=*c->highlight==row?*c->selected_font:*c->list_font;
        int32_t i=add(*c->scroll,row-1);
        /* Native file-list invariant: index valid and source fits 260 bytes. */
        const char *src=(i>=0 && i<*c->file_count)?*c->file_names+(*c->file_offsets)[i]:(const char *)0;
        size_t j=0;
        do {path[j]=src[j];} while(path[j++]);
        if(strip_extension) pharaoh_file_remove_extension(path);
        c->text(c->user_data,path,add(*c->origin_x,0xa0),add(*c->origin_y,0x72+row*16),font,0);
    }
    c->buttons(c->user_data,*c->origin_x,*c->origin_y,strip_extension?c->buttons_b:c->buttons_a,4);
    c->cursor_reset(c->user_data);
    c->text(c->user_data,strip_extension?c->input_b:c->input_a,add(*c->origin_x,0xa0),add(*c->origin_y,0x5a),*c->selected_font,0);
    c->cursor_draw(c->user_data,add(*c->origin_x,0xa0),add(*c->origin_y,0x5b),0xffff);
    c->finish(c->user_data);
}
void pharaoh_ui_file_list_draw_live(const PharaohFileMenuDrawContext *c) {file_list(c,0);}
void pharaoh_ui_file_list_without_extension_draw_live(const PharaohFileMenuDrawContext *c) {file_list(c,1);}
void pharaoh_ui_keypad_draw_live(const PharaohKeypadDrawContext *c,int32_t x,int32_t y) {
    c->panel(c->user_data,add(x,-16),add(y,-16),8,14);
    c->fill(c->user_data,x,y,96,30,0);
    if(*c->active>0) c->number(c->user_data,*c->value,'@',c->suffix,add(x,-8),add(y,3),96,*c->font,0xf800);
    for(int i=0;i<10;i++) {
        int32_t xx=add(x,5+30*(i%3)),yy=add(y,35+30*(i/3));
        uint16_t color=*c->highlight==i+1?0x2bf:0;
        c->rect(c->user_data,xx,yy,25,25,color);
        c->text(c->user_data,c->labels[i],xx,yy,25,*c->font,color);
    }
    for(int i=0;i<2;i++) {
        int32_t xx=add(x,i?5:35),yy=add(y,125+30*i),w=i?85:55;
        uint16_t color=*c->highlight==11+i?0x2bf:0;
        c->rect(c->user_data,xx,yy,w,25,color);
        c->centered(c->user_data,44,16+i,xx,add(yy,6),w,*c->normal_font,color,*c->origin_x,*c->origin_y);
    }
}
static void editor_line(const PharaohEditorStatusDrawContext *c,int32_t group,int32_t entry,int32_t x,int32_t y,uint16_t color) {
    c->language(c->user_data,group,entry,x,y,*c->font,color,*c->origin_x,*c->origin_y);
}
static int point_valid(const int16_t *p) {return p[0]!=-1 && p[1]!=-1;}
void pharaoh_ui_editor_status_draw_live(const PharaohEditorStatusDrawContext *c) {
    int32_t x=add(*c->panel_x,10);
    c->fill(c->user_data,add(x,-2),175,145,111,0);
    editor_line(c,49,*c->tool,x,177,0xfac1);
    uint16_t color;
    switch(*c->tool) {
    case 0:case 1:case 2:case 4:case 5:case 6:case 11:case 12:case 26:case 30:case 33:color=0xfac1;break;
    default:color=0x4208; /* 0xFAC1 + 0xFFFF4747 */ break;
    }
    editor_line(c,48,*c->brush,x,193,color);
    int32_t kind=*c->scenario_kind;
    editor_line(c,64,*c->scenario_mode==1?kind+102:kind==2?83:kind==1?82:84,x,209,0xfac1);
    if(c->earthquake_count(c->user_data)) {
        int ok=point_valid(c->event_points);
        editor_line(c,44,ok?58:57,x,211,ok?0x7e0:0xf800);
    }
    int ok=point_valid(c->event_points+2);
    editor_line(c,44,ok?224:59,x,225,ok?0x7e0:0xf800);
    ok=point_valid(c->event_points+4);
    editor_line(c,44,ok?225:61,x,239,ok?0x7e0:0xf800);
    int count=0;
    for(int i=0;i<16;i++) if(c->herd_x[i]!=-1 && c->herd_y[i]!=-1) ++count;
    /* Two native empty pointer-increment loops have no observable C side effect. */
    if(count<=1) editor_line(c,44,count?64:63,x,253,count?0x7e0:0xf800);
    else {
        *c->text_width=0;
        c->number(c->user_data,count,'@',c->suffix,x,253,*c->font,0x7e0,*c->origin_x,*c->origin_y);
        editor_line(c,44,65,add(x,*c->text_width),253,0x7e0);
    }
    int a=point_valid(c->entry_exit_points),b=point_valid(c->entry_exit_points+2);
    editor_line(c,44,a&&b?67:a||b?226:66,x,267,a&&b?0x7e0:0xf800);
    c->noop(c->user_data);c->noop(c->user_data);
}
static const PharaohGiftPlayerView *gift_player(const PharaohGiftDrawContext *c) {return &c->player_views[*c->player_id];}
static int gift_affordable(const PharaohGiftDrawContext *c,int i) {
    const PharaohGiftPlayerView *p=gift_player(c); return p->costs[i]<=*p->savings;
}
void pharaoh_ui_gift_draw_live(const PharaohGiftDrawContext *c) {
    for(int i=0;i<3;i++) {
        if(!gift_affordable(c,i)) {
            if(!i) c->multiline(c->user_data,52,70,add(*c->panel_x,160),add(*c->panel_y,224),352,*c->normal_font,0,*c->origin_x,*c->origin_y);
            continue;
        }
        int32_t dy=218+20*i;
        c->language(c->user_data,52,63+i,add(*c->panel_x,128),add(*c->panel_y,dy),*c->normal_font,0,*c->origin_x,*c->origin_y);
        int32_t font=*c->highlight==i+1?*c->selected_font:*c->normal_font;
        *c->text_width=0;
        c->language(c->user_data,52,add(gift_player(c)->variants[i],51+4*i),add(*c->panel_x,224),add(*c->panel_y,dy),font,0,*c->origin_x,*c->origin_y);
        c->number(c->user_data,gift_player(c)->costs[i],'@',c->suffix,add(add(*c->panel_x,224),*c->text_width),add(*c->panel_y,dy),font,0,*c->origin_x,*c->origin_y);
    }
    if(gift_affordable(c,0)) {
        c->centered(c->user_data,52,add(*gift_player(c)->selected,66),add(*c->panel_x,128),add(*c->panel_y,341),240,*c->button_font,0,*c->origin_x,*c->origin_y);
        c->border(c->user_data,1,add(*c->panel_x,128),add(*c->panel_y,336),240,20,*c->highlight==4,*c->origin_x,*c->origin_y);
    }
    c->border(c->user_data,1,add(*c->panel_x,400),add(*c->panel_y,336),160,20,*c->highlight==5,*c->origin_x,*c->origin_y);
}
