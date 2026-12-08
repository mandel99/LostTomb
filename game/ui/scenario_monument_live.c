#include "pharaoh/ui/scenario_monument_live.h"
#include "pharaoh/core/crt_qsort.h"
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(PharaohScenarioMonumentButton)==28,"native button stride");
#endif
_Static_assert(sizeof(PharaohMonumentMenuOption)==16,"native option stride");
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int descending(const void *a,const void *b) {
    int16_t x=*(const int16_t *)a,y=*(const int16_t *)b;
    return x>y?-1:x<y?1:0;
}
static void text(const PharaohScenarioMonumentLive *c,int32_t g,int32_t e,int32_t x,int32_t y){
    const PharaohWindowDrawOperations *d=c->draw;
    d->text(d->user_data,g,e,x,y,*c->normal_font,0,*c->origin_x,*c->origin_y);
}
void pharaoh_scenario_monument_draw_live(const PharaohScenarioMonumentLive *c) {
    const PharaohWindowDrawOperations *d=c->draw; void *u=d->user_data;
    int32_t x=*c->origin_x,y=*c->origin_y;
    d->panel(u,x,y,40,28);
    d->centered(u,13,3,x,add(y,422),608,*c->normal_font,0,*c->origin_x,*c->origin_y);
    for(int i=0;i<3;++i) {
        if(!c->valid_option(c->user,c->slots[i]) || !pharaoh_monument_menu_option_allowed(*c->phase&255u,c->options[c->slots[i]])) c->slots[i]=0;
    }
    pharaoh_crt_qsort(c->slots,3,2,descending);
    for(int i=0;i<3;++i) {
        const int16_t *r=c->buttons[i].rect;
        int32_t font=*c->normal_font;
        d->border_rect(u,1,r,*c->focus==i+1,0,0);
        d->centered_rect(u,198,c->slots[i],r,font,0,4,4,*c->origin_x,*c->origin_y);
    }
    int32_t ox=*c->origin_x,oy=*c->origin_y;
    d->border(u,1,add(ox,10),add(oy,166),270,100,0,ox,oy);
    ox=*c->origin_x;oy=*c->origin_y;
    d->centered(u,199,11,add(ox,10),add(oy,190),270,*c->normal_font,0,ox,oy);
    /* 56133C truncates through a 64-bit fistp and keeps the low DWORD. */
    int32_t rating=(int32_t)(int64_t)c->rating(c->user,1);
    c->number_centered(c->user,rating,'@',c->rating_suffix,add(*c->origin_x,10),add(*c->origin_y,214),270,*c->title_font,0);
    int32_t focus=*c->focus;
    *c->rating_enabled=(uint8_t)(rating!=0); *c->rating_goal=rating;
    const int16_t *phase_rect=c->phase_button->rect;
    d->border_rect(u,1,phase_rect,focus==19,0,0);
    d->centered_rect(u,311,(int32_t)(*c->phase&255u),phase_rect,*c->normal_font,0,4,4,*c->origin_x,*c->origin_y);
    int active=0;
    for(int i=0;i<3;++i) {
        uint32_t w=c->options[c->slots[i]].words[0];uint32_t type=w&65535u,sub=w>>16;
        if(type==1 || (type==2 && (sub==4||sub==8||sub==10||sub==11||sub==12||sub==13))) active=1;
    }
    if(!active) {for(int i=0;i<36;++i)c->resource_goals[i]=0;return;}
    text(c,44,213,add(x,290),add(y,400));
    int row=0; y=add(y,29);
    for(int32_t i=0;i<36;++i) {
        switch(i){case 1:case 8:case 10:case 13:case 15:case 17:case 18:case 19:case 20:case 23:case 24:case 25:case 26:case 28:case 30:break;default:continue;}
        d->sprite(u,add(*c->resource_image,i),add(x,350),add(y,-4));
        d->sprite(u,add(*c->resource_image,i),add(x,600),add(y,-4));
        text(c,23,i,add(x,450),y);
        d->border_rect(u,1,c->buttons[row+3].rect,*c->focus==row+4,0,0);
        /* Native has two equivalent call sites; scenario_mode read only for non-28. */
        if(i!=28) (void)*c->scenario_mode;
        if(!c->resource_allowed(c->user,i)) {text(c,18,6,add(x,385),y);c->resource_goals[i]=0;}
        else {
            if(c->resource_goals[i]>3200)c->resource_goals[i]=3200;
            d->number(u,c->resource_goals[i],'@',c->resource_suffix,add(x,385),y,*c->normal_font,0,*c->origin_x,*c->origin_y);
        }
        ++row; y=add(y,25);
    }
}
