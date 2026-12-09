#include "pharaoh/ui/dialog_controls_live.h"

#include "pharaoh/ui/window_ids.h"

#include <string.h>
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t blocks(int32_t n){return (int32_t)((uint32_t)n*16u);}
static const PharaohDialogPageControls *page(const PharaohDialogControlsLive *c){return c->pages+*c->page;}
static PharaohImageButtonRecord *category(const PharaohDialogControlsLive *c,int32_t n){return c->category_buttons[(n>=1 && n<=7)?n:0];}
static int32_t page_y(const PharaohDialogControlsLive *c,int32_t offset){return add(add(*c->y,blocks(page(c)->height)),offset);}
static int32_t dismiss_x(const PharaohDialogControlsLive *c){return add(add(*c->x,blocks(page(c)->width)),-0x26);}
static int32_t scroll_x(const PharaohDialogControlsLive *c){return add(add(*c->panel_x,blocks(*c->panel_w)),-1);}
static int32_t down_y(const PharaohDialogControlsLive *c){return add(add(*c->panel_y,blocks(*c->panel_h)),-0x1a);}
static int extra(const PharaohDialogControlsLive *c){int16_t t=page(c)->subtype;return t==1 || t==7;}
static int special(const PharaohDialogControlsLive *c,int32_t n){return n==8 && *c->special_flag!=0;}
static void draw(const PharaohDialogControlsLive *c,int32_t x,int32_t y,PharaohImageButtonRecord *b){pharaoh_image_buttons_draw(x,y,b,1,c->draw);}
static int32_t mouse(const PharaohDialogControlsLive *c,int32_t x,int32_t y,PharaohImageButtonRecord *b){return c->image_mouse(c->user,x,y,b,1);}
static void tip(const PharaohDialogControlsLive *c,int32_t x,int32_t y,PharaohImageButtonRecord *b,int32_t id){c->tooltip(c->user,x,y,b,1,id);}
static int32_t special_mouse(const PharaohDialogControlsLive *c){
    *c->focus=c->special_focus(c->user,*c->x,*c->y,3);
    return c->special_mouse(c->user,*c->x,*c->y,3);
}
/* 004C7340: mode is captured before any rendering callbacks. */
void pharaoh_message_dialog_draw_controls_live(const PharaohDialogControlsLive *c){
    int32_t n=*c->category;
    *c->draw_active=1;
    int mode=special(c,n);
    if(*c->video){
        if(mode)c->special_draw(c->user);
        else{
            draw(c,add(*c->x,0x10),add(*c->y,0x198),category(c,n));
            draw(c,add(*c->x,0x1b4),add(*c->y,0x19a),c->dismiss);
        }
        *c->force_refresh=0;
        return;
    }
    if(page(c)->type==0 && *c->history_count>0){
        draw(c,add(*c->x,0x10),page_y(c,-0x24),c->back);
        pharaoh_bitmap_text_draw_selection_native(c->font,c->text,c->selection,12,0,add(*c->x,0x34),page_y(c,-0x1f),*c->font_id,0);
        n=*c->category;
    }
    if(page(c)->type==2){
        if(mode)c->special_draw(c->user);
        else{
            draw(c,add(*c->x,0x10),page_y(c,-0x28),category(c,n));
            if(extra(c))draw(c,add(*c->x,0x40),add(*c->panel_y,0x24),c->extra);
        }
    }
    draw(c,dismiss_x(c),page_y(c,-0x24),c->dismiss);
    if(*c->show_scroll){
        draw(c,scroll_x(c),*c->panel_y,c->up);
        draw(c,scroll_x(c),down_y(c),c->down);
    }
}
/* 004C7770: the branch at 004C7BE2..004C7DA1 is recovered from the PE. */
void pharaoh_message_dialog_handle_controls_live(const PharaohDialogControlsLive *c){
    int32_t n=*c->category;
    int mode=special(c,n);
    if(*c->close_requested && !mode){pharaoh_message_dialog_close_live(c->close);return;}
    if(*c->video){
        if(mode){*c->force_refresh=0;(void)special_mouse(c);return;}
        if(mouse(c,add(*c->x,0x10),add(*c->y,0x198),category(c,n)))return;
        if(mouse(c,add(*c->x,0x1b4),add(*c->y,0x19a),c->dismiss))return;
        *c->force_refresh=0;
        return;
    }
    if(page(c)->type==0){
        tip(c,add(*c->x,0x10),page_y(c,-0x24),c->back,10);
        if(mouse(c,add(*c->x,0x10),page_y(c,-0x24),c->back))return;
        n=*c->category;
    }
    if(page(c)->type==2){
        if(mode){if(special_mouse(c))return;}
        else{
            if(mouse(c,add(*c->x,0x10),page_y(c,-0x24),category(c,n)))return;
            if(extra(c)){
                tip(c,add(*c->x,0x40),add(*c->panel_y,0x24),c->extra,15);
                if(mouse(c,add(*c->x,0x40),add(*c->panel_y,0x24),c->extra))return;
            }
        }
    }
    if(!mode){
        tip(c,dismiss_x(c),page_y(c,-0x24),c->dismiss,11);
        if(mouse(c,dismiss_x(c),page_y(c,-0x24),c->dismiss))return;
    }
    tip(c,scroll_x(c),*c->panel_y,c->up,12);
    if(mouse(c,scroll_x(c),*c->panel_y,c->up))return;
    tip(c,scroll_x(c),down_y(c),c->down,13);
    if(mouse(c,scroll_x(c),down_y(c),c->down))return;
    if(c->scrollbar(c->user) || mode)return;
    int32_t destination=c->link_hit(c->user);
    if(destination<0)return;
    int32_t i=*c->history_count;
    if(i<199){
        c->history_page[i]=*c->page;
        c->history_scroll[i]=*c->scroll;
        *c->history_count=add(i,1);
    }
    *c->page=destination;
    *c->scroll=0;*c->drag=0;*c->link_state=0;
    pharaoh_rich_text_reset_links(c->rich);
    *c->redraw=1;
}

/* Complete C translation of Pharaoh.exe 0x004C7E90: parameter 0 scrolls up
   a line and 1 down, within 0..maximum. */
void pharaoh_message_dialog_scroll_line(const PharaohDialogButtonActions *c)
{
    if (c->button_parameter == 0) {
        if (*c->scroll > 0) --*c->scroll;
    } else if (c->button_parameter == 1) {
        if (*c->scroll < *c->scroll_maximum) ++*c->scroll;
    }
    c->reset_links(c->user_data);
    *c->link_state = 0;
    *c->redraw = 2;
}

/* Complete C translation of Pharaoh.exe 0x004C7EE0: pop the page history. */
void pharaoh_message_dialog_back(const PharaohDialogButtonActions *c)
{
    const int32_t count = *c->history_count;
    if (count <= 0) return;
    *c->page = c->history_page[count - 1];
    *c->history_count = count - 1;
    *c->scroll = c->history_scroll[count - 1];
    c->reset_links(c->user_data);
    *c->drag = 0;
    *c->link_state = 0;
    *c->redraw = 1;
}

/* Complete C translation of Pharaoh.exe 0x004E2380: centre the city on the
   message's tile; a page of type 7 asks the problem group (+0) first. */
void pharaoh_message_dialog_go_to(const PharaohDialogButtonActions *c)
{
    int16_t type;
    int32_t tile, group;
    const uint8_t *const message = c->messages + (uint32_t)c->current_message * 0x30u;
    memcpy(&type, c->pages + (uint32_t)*c->page * 0x50u + 2u, 2);
    memcpy(&tile, message + 4, 4);
    if (type == 7) {
        memcpy(&group, message, 4);
        const int32_t problem = c->problem_tile(c->user_data, group);
        if (problem > 0) tile = problem;
    }
    if (tile > 0 && tile < 0xcb10) c->focus_tile(c->user_data, tile);
    *c->current_window = WindowCity;
    *c->redraw = 1;
}
