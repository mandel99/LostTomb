#include "ui/AdvisorPanelsLive.h"
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t Sar(int32_t v,int32_t s){uint32_t n=(uint32_t)s&31u,u=(uint32_t)v;if(!n)return v;return (int32_t)((u>>n)|((v<0?UINT32_MAX:0u)<<(32u-n)));}
static int32_t Sample(const HistoryGraphLive *c,int32_t n,int32_t i){return PopulationHistoryAtMonth(c->histories[*c->graph->player],n,i);}
void AdvisorPopulationHistoryLive(const HistoryGraphLive *c,int32_t large,int32_t x,int32_t y){
    AdvisorGraphsLive *g=c->graph;
    int32_t count=c->calendar->players[*c->calendar->currentPlayer].populationHistory.recordedCount;
    int32_t n=count<=20?20:count<=40?40:count<=100?100:count<=200?200:400;
    if(!large)n=n<=40?20:100;
    int32_t max=0;
    for(int32_t i=0;i<n;++i){int32_t v=Sample(c,n,i);if(v>max)max=v;}
    PopulationGraphScale(max,g->scale,g->shift);
    if(!large){
        *g->shift=Add(*g->shift,2);
        for(int32_t i=0;i<n;++i){int32_t v=Sar(Sample(c,n,i),*g->shift);if(v>0){
            if(n==20)GraphicsFillRect(g->graphics,Add(x,i*5),Add(Sub(y,v),50),4,Add(v,1),0xf800);
            else GraphicsDrawLine(g->graphics,Add(x,i),Add(Sub(y,v),50),Add(x,i),Add(y,50),0xf800);
        }}return;
    }
    BitmapTextDrawNumberCenteredNative(g->number,g->scratch,*g->scale,'@',g->suffix,Add(x,-66),Add(y,-3),60,*g->fontId,0);
    BitmapTextDrawNumberCenteredNative(g->number,g->scratch,*g->scale/2,'@',g->suffix,Add(x,-66),Add(y,96),60,*g->fontId,0);
    BitmapTextDrawNumberCenteredNative(g->number,g->scratch,0,'@',g->suffix,Add(x,-66),Add(y,196),60,*g->fontId,0);
    PopulationGraphDates(c->calendar,n);
    int32_t yy=Add(y,210);
    *c->textWidth=0;
    UiTextDrawLanguage(g->text,g->font,25,c->calendar->dates->startMonth,Add(x,-20),yy,*g->fontId,0,*g->originX,*g->originY);
    c->year(c->user,0,c->calendar->dates->startYear,Add(Add(x,-20),*c->textWidth),yy,*g->fontId,0);
    *c->textWidth=0;
    UiTextDrawLanguage(g->text,g->font,25,c->calendar->dates->endMonth,Add(x,380),yy,*g->fontId,0,*g->originX,*g->originY);
    c->year(c->user,0,c->calendar->dates->endYear,Add(Add(x,380),*c->textWidth),yy,*g->fontId,0);
    *g->clipBottom=Add(y,200);
    for(int32_t i=0;i<n;++i){int32_t v=Sample(c,n,i);v=*g->shift==-1?(int32_t)((uint32_t)v<<1):Sar(v,*g->shift);
        if(v>0){int32_t top=Add(Sub(y,v),200);
            if(n==400)GraphicsDrawLine(g->graphics,Add(x,i),top,Add(x,i),Add(y,199),0xf800);
            else {int32_t variant=n==20?0:n==40?1:n==100?2:3;ImageDraw(g->drawing,Add(*g->imageBase,variant),Add(x,i*(400/n)),top);}
        }}
    *g->clipBottom=*g->screenHeight;
}
#define X(v) Add(*c->x,(v))
#define Y(v) Add(*c->y,(v))
#define P (*c->player)
#define O *c->originX,*c->originY
#define LANG(g,e,x,y,f) c->language(c->user,g,e,X(x),Y(y),f,0,O)
#define NUM(v,s,x,y) c->number(c->user,v,'@',s,X(x),Y(y),*c->bodyFont,0,O)
#define BORDER(x,y,w,h,sel) c->border(c->user,0,X(x),Y(y),w,h,sel,O)
#define CENTER(e,x,y,w) c->centered(c->user,52,e,X(x),Y(y),w,*c->bodyFont,0,O)
void AdvisorPoliticalControlsLive(const PoliticalPanelLive *c){
    if(*c->mode<=5)return;
    c->inner(c->user,X(64),Y(324),32,6,O);
    LANG(32,*c->playerViews[P].title,72,338,*c->titleFont);
    *c->textWidth=0;LANG(52,1,72,372,*c->bodyFont);
    NUM(*c->playerViews[P].savings,c->savingsSuffix,Add(80,*c->textWidth),372);
    *c->textWidth=0;NUM(*c->playerViews[P].festivalEventsCurrentYear,c->emptySuffix,250,372);
    LANG(52,79,Add(250,*c->textWidth),372,*c->bodyFont);
    BORDER(320,352,250,20,*c->focus==1);CENTER(2,320,357,250);
    if(!*c->playerViews[P].mansionPlaced){LANG(52,78,100,398,*c->bodyFont);}else{
        BORDER(70,393,500,20,*c->focus==2);*c->textWidth=0;
        LANG(52,Add(*c->playerViews[P].rankClamped,4),120,398,*c->bodyFont);
        NUM(*c->playerViews[P].salary,c->emptySuffix,Add(120,*c->textWidth),398);
        LANG(52,3,Add(120,*c->textWidth),398,*c->bodyFont);
    }
    BORDER(320,330,250,20,*c->focus==3);CENTER(49,320,335,250);
    for(int32_t i=0;i<5;++i){int32_t focus=*c->focus==i+4;if(c->available(c->user,i)){BORDER(38,96+42*i,560,40,focus);}}
}
