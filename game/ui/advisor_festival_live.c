#include "pharaoh/ui/advisor_festival_live.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/ui/window_ids.h"
#include <string.h>
static const PharaohScenarioPlayerRuntime *player_record(const PharaohAdvisorFestivalLive *c){
    return (const PharaohScenarioPlayerRuntime *)(const void *)&c->players[*c->current_player];
}
void pharaoh_advisor_festival_costs_live(const PharaohAdvisorFestivalLive *c){
    const PharaohWindowGlobals *w=c->window;const PharaohWindowDrawOperations *d=c->draw;void *u=d->user_data;
    int32_t saved=0;
    for(int32_t i=0;i<3;++i){int32_t y=0xd8+i*30;
        d->border(u,1,*w->panel_x+0x66,*w->panel_y+y,0x1ae,0x1a,*w->focus==6+i,*w->origin_x,*w->origin_y);
        *w->text_width=0;
        d->text(u,0x3a,0x1f+i,*w->panel_x+0x6e,*w->panel_y+y+8,w->fonts[0],0,*w->origin_x,*w->origin_y);
        if(i==2)saved=*w->text_width;
        c->amount(u,8,0,player_record(c)->festival_costs[i],*w->panel_x+0x6e+*w->text_width,*w->panel_y+y+8,w->fonts[0],0);
    }
    *w->text_width=(int32_t)((uint32_t)*w->text_width+(uint32_t)saved);
    d->number(u,player_record(c)->festival_grand_beer,'@',c->space_text,*w->panel_x+0x78+*w->text_width,*w->panel_y+0x11c,w->fonts[0],0,*w->origin_x,*w->origin_y);
    d->text(u,0x17,0xf,*w->panel_x+0x78+*w->text_width,*w->panel_y+0x11c,w->fonts[0],0,*w->origin_x,*w->origin_y);
    if(player_record(c)->treasury<-4999){
        for(int32_t i=0;i<3;++i)d->grey_rect(u,*w->panel_x+0x68,*w->panel_y+0xda+i*30,0x1aa,0x16,0);
    }else if(player_record(c)->festival_grand_unavailable)d->grey_rect(u,*w->panel_x+0x68,*w->panel_y+0x116,0x1aa,0x16,0);
}
void pharaoh_advisor_festival_status_live(const PharaohAdvisorFestivalLive *c){
    const PharaohWindowGlobals *w=c->window;const PharaohWindowDrawOperations *d=c->draw;void *u=d->user_data;
    d->inner_panel(u,*w->panel_x+0x30,*w->panel_y+0x140,0x22,6,*w->origin_x,*w->origin_y);
    d->sprite(u,*c->festival_image+15,*w->panel_x+0x1cc,*w->panel_y+0x143);
    *w->text_width=0;
    c->amount(u,8,4,player_record(c)->months_since_festival,*w->panel_x+0x70,*w->panel_y+0x148,w->fonts[4],0);
    d->text(u,0x3a,15,*w->panel_x+0x70+*w->text_width,*w->panel_y+0x148,w->fonts[4],0,*w->origin_x,*w->origin_y);
    int32_t kind=player_record(c)->festival_size,entry;
    if(kind){
        int32_t limit=kind==1?2:kind==2?3:4,base=kind==1?10:kind==2?20:31;
        *w->text_width=0;
        d->text(u,0x3a,player_record(c)->festival_months_left>limit?0x35:0x22,*w->panel_x+0x66,*w->panel_y+0x160,w->fonts[4],0,*w->origin_x,*w->origin_y);
        int32_t months=player_record(c)->festival_months_left;entry=(int32_t)((uint32_t)base+(uint32_t)months-1u);
        if(months==1)d->text(u,0x3a,0x36,*w->panel_x+0x66+*w->text_width,*w->panel_y+0x160,w->fonts[4],0,*w->origin_x,*w->origin_y);
        else d->text(u,0xa0,(int32_t)((uint32_t)months+(uint32_t)*c->month)%12,*w->panel_x+0x66+*w->text_width,*w->panel_y+0x160,w->fonts[4],0,*w->origin_x,*w->origin_y);
    }else if(player_record(c)->festival_wait_a&&player_record(c)->festival_wait_b){
        d->centered(u,0x3a,0x34,*w->panel_x+0x66,*w->panel_y+0x160,300,w->fonts[4],0,*w->origin_x,*w->origin_y);
        int32_t value=player_record(c)->months_since_festival;entry=value<=1?7:8+(value>6);
    }else {
        d->centered(u,0x3a,0x10,*w->panel_x+0x66,*w->panel_y+0x160,300,w->fonts[4],0,*w->origin_x,*w->origin_y);
        int32_t value=player_record(c)->months_since_festival;entry=value<=1?0:value<=6?1:value<=12?2:value<=18?3:value<=24?4:5+(value>30);
    }
    c->multiline(u,0x127,entry,*w->panel_x+0x38,*w->panel_y+0x175,0x17c,w->fonts[4],0,*w->origin_x,*w->origin_y);
    c->festival_tail(u);
}
void pharaoh_advisor_festival_dialog_live(const PharaohAdvisorFestivalLive *c,
    const int16_t *gods_enabled,uint8_t *player){
    const PharaohWindowGlobals *w=c->window;const PharaohWindowDrawOperations *d=c->draw;void *u=d->user_data;
    PharaohScenarioPlayerRuntime *const record=(PharaohScenarioPlayerRuntime *)(void *)player;
    int32_t selected;
    d->panel(u,*w->panel_x+0x30,*w->panel_y+0x30,0x22,0x14);
    for(int32_t god=0,x=0;god<5;++god,x+=100){
        selected=record->festival_god_choice;
        if(gods_enabled[god]==0){
            if(god==selected){++selected;record->festival_god_choice=selected;}
            d->sprite(u,*c->festival_image+0x10+god,*w->panel_x+x+0x46,*w->panel_y+0x60);
            d->grey_rect(u,*w->panel_x+x+0x4b,*w->panel_y+0x65,0x48,0x52,0);
        }else if(god==selected){
            d->border(u,1,*w->panel_x+x+0x42,*w->panel_y+0x5c,0x5a,100,1,*w->origin_x,*w->origin_y);
            d->sprite(u,*c->festival_image+0x15+god,*w->panel_x+x+0x46,*w->panel_y+0x60);
        }else d->sprite(u,*c->festival_image+0x10+god,*w->panel_x+x+0x46,*w->panel_y+0x60);
    }
    selected=record->festival_god_choice;
    if(selected<5)
        d->centered(u,0x3a,selected+0x19,*w->panel_x+0x30,*w->panel_y+0x3c,0x220,w->fonts[10],0,*w->origin_x,*w->origin_y);
    pharaoh_advisor_festival_costs_live(c);
    *w->text_width=0;
    d->text(u,0x3a,player_record(c)->festival_size_choice+0x1e,*w->panel_x+0xb4,*w->panel_y+0x142,w->fonts[0],0,*w->origin_x,*w->origin_y);
}
