#include "ui/AdvisorFestivalLive.h"
#include "scenario/PlayerRecord.h"
#include "ui/WindowIds.h"
#include <string.h>
#include "religion/GodIds.h"
static const ScenarioPlayerRuntime *PlayerRecord(const AdvisorFestivalLive *c){
    return (const ScenarioPlayerRuntime *)(const void *)&c->players[*c->currentPlayer];
}
void AdvisorFestivalCostsLive(const AdvisorFestivalLive *c){
    const WindowGlobals *w=c->window;const WindowDrawOperations *d=c->draw;void *u=d->userData;
    int32_t saved=0;
    for(int32_t i=0;i<3;++i){int32_t y=0xd8+i*30;
        d->border(u,1,*w->panelX+0x66,*w->panelY+y,0x1ae,0x1a,*w->focus==6+i,*w->originX,*w->originY);
        *w->textWidth=0;
        d->text(u,0x3a,0x1f+i,*w->panelX+0x6e,*w->panelY+y+8,w->fonts[0],0,*w->originX,*w->originY);
        if(i==2)saved=*w->textWidth;
        c->amount(u,8,0,PlayerRecord(c)->festivalCosts[i],*w->panelX+0x6e+*w->textWidth,*w->panelY+y+8,w->fonts[0],0);
    }
    *w->textWidth=(int32_t)((uint32_t)*w->textWidth+(uint32_t)saved);
    d->number(u,PlayerRecord(c)->festivalGrandBeer,'@',c->spaceText,*w->panelX+0x78+*w->textWidth,*w->panelY+0x11c,w->fonts[0],0,*w->originX,*w->originY);
    d->text(u,0x17,0xf,*w->panelX+0x78+*w->textWidth,*w->panelY+0x11c,w->fonts[0],0,*w->originX,*w->originY);
    if(PlayerRecord(c)->treasury<-4999){
        for(int32_t i=0;i<3;++i)d->greyRect(u,*w->panelX+0x68,*w->panelY+0xda+i*30,0x1aa,0x16,0);
    }else if(PlayerRecord(c)->festivalGrandUnavailable)d->greyRect(u,*w->panelX+0x68,*w->panelY+0x116,0x1aa,0x16,0);
}
void AdvisorFestivalStatusLive(const AdvisorFestivalLive *c){
    const WindowGlobals *w=c->window;const WindowDrawOperations *d=c->draw;void *u=d->userData;
    d->innerPanel(u,*w->panelX+0x30,*w->panelY+0x140,0x22,6,*w->originX,*w->originY);
    d->sprite(u,*c->festivalImage+15,*w->panelX+0x1cc,*w->panelY+0x143);
    *w->textWidth=0;
    c->amount(u,8,4,PlayerRecord(c)->monthsSinceFestival,*w->panelX+0x70,*w->panelY+0x148,w->fonts[4],0);
    d->text(u,0x3a,15,*w->panelX+0x70+*w->textWidth,*w->panelY+0x148,w->fonts[4],0,*w->originX,*w->originY);
    int32_t kind=PlayerRecord(c)->festivalSize,entry;
    if(kind){
        int32_t limit=kind==1?2:kind==2?3:4,base=kind==1?10:kind==2?20:31;
        *w->textWidth=0;
        d->text(u,0x3a,PlayerRecord(c)->festivalMonthsLeft>limit?0x35:0x22,*w->panelX+0x66,*w->panelY+0x160,w->fonts[4],0,*w->originX,*w->originY);
        int32_t months=PlayerRecord(c)->festivalMonthsLeft;entry=(int32_t)((uint32_t)base+(uint32_t)months-1u);
        if(months==1)d->text(u,0x3a,0x36,*w->panelX+0x66+*w->textWidth,*w->panelY+0x160,w->fonts[4],0,*w->originX,*w->originY);
        else d->text(u,0xa0,(int32_t)((uint32_t)months+(uint32_t)*c->month)%12,*w->panelX+0x66+*w->textWidth,*w->panelY+0x160,w->fonts[4],0,*w->originX,*w->originY);
    }else if(PlayerRecord(c)->festivalWaitA&&PlayerRecord(c)->festivalWaitB){
        d->centered(u,0x3a,0x34,*w->panelX+0x66,*w->panelY+0x160,300,w->fonts[4],0,*w->originX,*w->originY);
        int32_t value=PlayerRecord(c)->monthsSinceFestival;entry=value<=1?7:8+(value>6);
    }else {
        d->centered(u,0x3a,0x10,*w->panelX+0x66,*w->panelY+0x160,300,w->fonts[4],0,*w->originX,*w->originY);
        int32_t value=PlayerRecord(c)->monthsSinceFestival;entry=value<=1?0:value<=6?1:value<=12?2:value<=18?3:value<=24?4:5+(value>30);
    }
    c->multiline(u,0x127,entry,*w->panelX+0x38,*w->panelY+0x175,0x17c,w->fonts[4],0,*w->originX,*w->originY);
    c->festivalTail(u);
}
void AdvisorFestivalDialogLive(const AdvisorFestivalLive *c,
    const int16_t *godsEnabled,uint8_t *player){
    const WindowGlobals *w=c->window;const WindowDrawOperations *d=c->draw;void *u=d->userData;
    ScenarioPlayerRuntime *const record=(ScenarioPlayerRuntime *)(void *)player;
    int32_t selected;
    d->panel(u,*w->panelX+0x30,*w->panelY+0x30,0x22,0x14);
    for(int32_t god=Osiris,x=0;god<GodCount;++god,x+=100){
        selected=record->festivalGodChoice;
        if(godsEnabled[god]==0){
            if(god==selected){++selected;record->festivalGodChoice=selected;}
            d->sprite(u,*c->festivalImage+0x10+god,*w->panelX+x+0x46,*w->panelY+0x60);
            d->greyRect(u,*w->panelX+x+0x4b,*w->panelY+0x65,0x48,0x52,0);
        }else if(god==selected){
            d->border(u,1,*w->panelX+x+0x42,*w->panelY+0x5c,0x5a,100,1,*w->originX,*w->originY);
            d->sprite(u,*c->festivalImage+0x15+god,*w->panelX+x+0x46,*w->panelY+0x60);
        }else d->sprite(u,*c->festivalImage+0x10+god,*w->panelX+x+0x46,*w->panelY+0x60);
    }
    selected=record->festivalGodChoice;
    if(selected<5)
        d->centered(u,0x3a,selected+0x19,*w->panelX+0x30,*w->panelY+0x3c,0x220,w->fonts[10],0,*w->originX,*w->originY);
    AdvisorFestivalCostsLive(c);
    *w->textWidth=0;
    d->text(u,0x3a,PlayerRecord(c)->festivalSizeChoice+0x1e,*w->panelX+0xb4,*w->panelY+0x142,w->fonts[0],0,*w->originX,*w->originY);
}
