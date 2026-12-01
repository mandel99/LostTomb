#include "pharaoh/ui/selection_list_live.h"
#include <stddef.h>
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t mul(int32_t a,int32_t b){return (int32_t)((uint32_t)a*(uint32_t)b);}
_Static_assert(sizeof(PharaohEmpireHitObject)==0x62,"native empire stride");
static int32_t label(const PharaohSelectionListLive *c,int32_t index,int32_t empire,int32_t special){
    int32_t entry=c->entries[index];
    if(special&&*c->special_mode==1&&*c->group==23&&entry==19){
        /* Native byte +0x19, not the low byte of expanded_x. */
        return c->special_entries[c->empire_objects[empire].reserved_18[1]][0];
    }
    return add(*c->base_entry,entry);
}
static void row(const PharaohSelectionListLive *c,int32_t i,int32_t px,int32_t py,uint16_t color,int32_t entry){
    const PharaohScenarioPanelDrawLive *d=&c->draw;
    c->centered_rect(d->user,*c->group,entry,&c->entry_buttons[i].bounds.left,*d->normal_font,color,px,py,*d->origin_x,*d->origin_y);
}
void pharaoh_ui_selection_list_live(const PharaohSelectionListLive *c,int32_t x,int32_t y,int32_t split){
    const PharaohScenarioPanelDrawLive *d=&c->draw;
    int32_t n=*c->count,empire=*c->empire_index;
    int32_t width=split<n?mul(*c->columns,13):13;
    int32_t height=add(mul(split<n?split:n,split<n?20:21),24)/16;
    d->panel(d->user,x,y,width,height);
    if(*c->has_footer){
        n=*c->count;
        int32_t fy=add(add(y,-25),mul(split<n?split:n,20));
        int32_t fx=add(add(x,-218),mul(*c->columns,208));
        PharaohGenericButton *b=c->footer_button;
        b->bounds.top=(int16_t)fy;b->left_action=c->footer_on;b->bounds.bottom=(int16_t)add(fy,30);
        b->bounds.left=(int16_t)fx;b->bounds.right=(int16_t)add(fx,200);
        if(!*c->footer_entry)b->left_action=c->footer_off;
        int32_t focused=c->focus_button(d->user,0,0,b,1,*d->origin_x,*d->origin_y);
        int32_t selected=c->layout_button(d->user,0,0,b,1,focused);
        if(c->handle_button(d->user,0,0,b,1))return;
        c->border(d->user,1,fx,fy,200,30,selected==1,*d->origin_x,*d->origin_y);
        d->centered(d->user,304,*c->footer_entry,fx,add(fy,8),200,*d->normal_font,0,*d->origin_x,*d->origin_y);
    }
    int32_t px=sub(x,*d->origin_x),py=sub(y,*d->origin_y);
    n=*c->count;
    if(split<n){
        for(int32_t i=0;i<split;++i){int32_t f=*d->focus;uint16_t color=f==i+1?0x2bf:0;if(*c->suppress_highlight&&f==1)color=0;
            row(c,i,px,py,color,label(c,i,empire,1));}
        for(int32_t j=0;j<sub(*c->count,split);++j){int32_t i=add(split,j),f=*d->focus;uint16_t color=f==add(i,1)?0x2bf:0;
            if(*c->suppress_highlight&&f==add(split,1))color=0;
            row(c,i,px,py,color,label(c,i,empire,1));}
    }else{
        for(int32_t i=0;i<*c->count;++i){int32_t f=*d->focus;uint16_t color=f==i+1?0x2bf:0;
            if(*c->suppress_highlight&&(f==1||f==split))color=0;
            row(c,i,px,py,color,label(c,i,empire,0));}
    }
}
