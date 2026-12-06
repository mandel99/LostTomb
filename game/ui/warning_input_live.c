#include "pharaoh/ui/warning_input_live.h"
#include "pharaoh/ui/window_ids.h"
static void coordinates(const PharaohWarningInputLive *c,int32_t n,int32_t *x,int32_t *y){
    const PharaohWarningScrollLive *s=c->scroll;
    if(n==0){*x=*c->outer_x+16;*y=*c->outer_y+*c->outer_height*16-42;}
    else if(n==1){*x=*c->outer_x+*c->outer_width*16-38;*y=*c->outer_y+*c->outer_height*16-36;}
    else {*x=*s->x+*s->width_blocks*16;*y=*s->y+(n==3?*s->height_blocks*16-26:0);}
}
void pharaoh_warning_window_input_live(const PharaohWarningInputLive *c){
    for(int32_t i=0;i<4;++i){int32_t x,y;coordinates(c,i,&x,&y);c->tooltip(c->user,x,y,c->image_buttons[i],1,i<2?10+i:12);
        coordinates(c,i,&x,&y);if(c->image_mouse(c->user,x,y,c->image_buttons[i],1))return;}
    *c->list_focus=c->focus(c->user,*c->scroll->x,*c->scroll->y+4,c->list_buttons,10);
    if(c->generic_mouse(c->user,*c->scroll->x,*c->scroll->y+4,c->list_buttons,10))return;
    *c->close_focus=c->focus(c->user,*c->outer_x+(*c->outer_width*16)/2-140,*c->outer_y+*c->outer_height*16-40,c->close_button,1);
    if(c->generic_mouse(c->user,*c->outer_x+(*c->outer_width*16)/2-140,*c->outer_y+*c->outer_height*16-40,c->close_button,1))return;
    if(pharaoh_warning_scroll_drag_live(c->scroll))return;
    if(*c->escape_pressed){*c->window=WindowCity;*c->redraw=1;}
}
