#include "ui/ScenarioGoalsLive.h"
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static void Label(const ScenarioGoalsLive*c,int32_t e,int32_t x,int32_t y,int32_t font){const WindowDrawOperations*d=c->draw;d->text(d->userData,44,e,x,y,font,0,*c->originX,*c->originY);}
static void Center(const ScenarioGoalsLive*c,int32_t g,int32_t e,int32_t x,int32_t y,int32_t w){const WindowDrawOperations*d=c->draw;d->centered(d->userData,g,e,x,y,w,*c->normalFont,0,*c->originX,*c->originY);}
static void Border(const ScenarioGoalsLive*c,int32_t x,int32_t y,int32_t w,int32_t focus){const WindowDrawOperations*d=c->draw;d->border(d->userData,0,x,y,w,30,focus!=0&&*c->focus==focus,*c->originX,*c->originY);}
static void Num(const ScenarioGoalsLive*c,int32_t value,int32_t x,int32_t y,int32_t w){c->numberCentered(c->user,value,'@',c->suffix,x,y,w,*c->normalFont,0);}
static void Date(const ScenarioGoalsLive*c,const volatile int32_t*value,int32_t x,int32_t y){
    const WindowDrawOperations*d=c->draw;
    *c->textWidth=0;
    d->number(d->userData,*value,'+',c->suffix,Add(x,0x1a4),y,*c->normalFont,0,*c->originX,*c->originY);
    c->year(c->user,0,Add(*c->startYear,*value),Add(Add(x,0x1ae),*c->textWidth),y,*c->normalFont,0);
}
void ScenarioGoalsDrawLive(const ScenarioGoalsLive*c){
    const WindowDrawOperations*d=c->draw;
    int32_t x=Add(*c->originX,16),y=Add(*c->originY,32);
    int32_t left=Add(x,0x12c),right=Add(x,0x190),lx=Add(x,0x32);
    d->panel(d->userData,x,y,38,28);
    Label(c,48,Add(x,10),Add(y,10),*c->titleFont);
    Center(c,13,3,x,Add(y,0x1a8),608);
    Label(c,107,lx,Add(y,0x45),*c->normalFont);
    Border(c,left,Add(y,0x3c),80,15);Center(c,18,*c->scenarioMode,left,Add(y,0x45),80);
    Border(c,right,Add(y,0x3c),180,16);Num(c,*c->goalPhase,right,Add(y,0x45),180);
    Label(c,210,lx,Add(y,0x6d),*c->normalFont);
    Border(c,left,Add(y,0x64),80,17);Num(c,*c->goalCount,left,Add(y,0x6d),80);
    int32_t extra=*c->goalCount>1?20:0;
    Border(c,right,Add(y,0x64),180,18);Center(c,29,Add(*c->goalType,extra),right,Add(y,0x6d),180);
    Label(c,50,lx,Add(y,0x95),*c->normalFont);
    Border(c,left,Add(y,0x8c),80,1);Center(c,18,*c->scenarioMode?0:c->goalFlags[0],left,Add(y,0x95),80);
    Border(c,right,Add(y,0x8c),180,2);Num(c,*c->goalPopulation,right,Add(y,0x95),180);
    Label(c,51,lx,Add(y,0xbd),*c->normalFont);
    Border(c,left,Add(y,0xb4),80,3);
    /* Native hidden label is deliberately moved 1600 pixels down. */
    if(*c->scenarioMode)Center(c,18,0,left,Add(y,0x6fd),80);
    else Center(c,18,c->goalFlags[1],left,Add(y,0xbd),80);
    Border(c,right,Add(y,0xb4),180,4);Num(c,*c->goalProsperity,right,Add(y,0xbd),180);
    Label(c,52,lx,Add(y,0xe5),*c->normalFont);
    Border(c,left,Add(y,0xdc),80,0);
    /* Font is captured before native goal count call. */
    int32_t font=*c->normalFont;int32_t count=c->goalTextCount(c->user);
    c->numberCentered(c->user,count,'@',c->suffix,left,Add(y,0xe5),80,font,0);
    Border(c,right,Add(y,0xdc),180,6);Center(c,44,201,right,Add(y,0xe5),180);
    Label(c,53,lx,Add(y,0x10d),*c->normalFont);
    Border(c,left,Add(y,0x104),80,7);Center(c,18,*c->scenarioMode?0:c->goalFlags[3],left,Add(y,0x10d),80);
    Border(c,right,Add(y,0x104),180,8);Num(c,*c->goalRating,right,Add(y,0x10d),180);
    Label(c,54,lx,Add(y,0x135),*c->normalFont);
    Border(c,left,Add(y,0x12c),80,9);Center(c,18,*c->scenarioMode?0:*c->survivalGoalEnabled,left,Add(y,0x135),80);
    Border(c,right,Add(y,0x12c),180,10);Date(c,c->survivalYears,x,Add(y,0x135));
    Label(c,55,lx,Add(y,0x15d),*c->normalFont);
    Border(c,left,Add(y,0x154),80,11);Center(c,18,*c->scenarioMode?0:*c->deadlineGoalEnabled,left,Add(y,0x15d),80);
    Border(c,right,Add(y,0x154),180,12);Date(c,c->deadlineYears,x,Add(y,0x15d));
    Label(c,56,lx,Add(y,0x185),*c->normalFont);
    Border(c,left,Add(y,0x17c),80,13);Center(c,18,*c->scenarioMode?0:*c->populationGoalEnabled,left,Add(y,0x185),80);
    Border(c,right,Add(y,0x17c),180,14);Num(c,*c->populationGoal,right,Add(y,0x185),180);
}
