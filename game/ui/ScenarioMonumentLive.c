#include "ui/ScenarioMonumentLive.h"
#include "core/CrtQsort.h"
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(ScenarioMonumentButton)==28,"native button stride");
#endif
_Static_assert(sizeof(MonumentMenuOption)==16,"native option stride");
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int Descending(const void *a,const void *b) {
    int16_t x=*(const int16_t *)a,y=*(const int16_t *)b;
    return x>y?-1:x<y?1:0;
}
static void Text(const ScenarioMonumentLive *c,int32_t g,int32_t e,int32_t x,int32_t y){
    const WindowDrawOperations *d=c->draw;
    d->text(d->userData,g,e,x,y,*c->normalFont,0,*c->originX,*c->originY);
}
void ScenarioMonumentDrawLive(const ScenarioMonumentLive *c) {
    const WindowDrawOperations *d=c->draw; void *u=d->userData;
    int32_t x=*c->originX,y=*c->originY;
    d->panel(u,x,y,40,28);
    d->centered(u,13,3,x,Add(y,422),608,*c->normalFont,0,*c->originX,*c->originY);
    for(int i=0;i<3;++i) {
        if(!c->validOption(c->user,c->slots[i]) || !MonumentMenuOptionAllowed(*c->phase&255u,c->options[c->slots[i]])) c->slots[i]=0;
    }
    CrtQsort(c->slots,3,2,Descending);
    for(int i=0;i<3;++i) {
        const int16_t *r=c->buttons[i].rect;
        int32_t font=*c->normalFont;
        d->borderRect(u,1,r,*c->focus==i+1,0,0);
        d->centeredRect(u,198,c->slots[i],r,font,0,4,4,*c->originX,*c->originY);
    }
    int32_t ox=*c->originX,oy=*c->originY;
    d->border(u,1,Add(ox,10),Add(oy,166),270,100,0,ox,oy);
    ox=*c->originX;oy=*c->originY;
    d->centered(u,199,11,Add(ox,10),Add(oy,190),270,*c->normalFont,0,ox,oy);
    /* 56133C truncates through a 64-bit fistp and keeps the low DWORD. */
    int32_t rating=(int32_t)(int64_t)c->rating(c->user,1);
    c->numberCentered(c->user,rating,'@',c->ratingSuffix,Add(*c->originX,10),Add(*c->originY,214),270,*c->titleFont,0);
    int32_t focus=*c->focus;
    *c->ratingEnabled=(uint8_t)(rating!=0); *c->ratingGoal=rating;
    const int16_t *phaseRect=c->phaseButton->rect;
    d->borderRect(u,1,phaseRect,focus==19,0,0);
    d->centeredRect(u,311,(int32_t)(*c->phase&255u),phaseRect,*c->normalFont,0,4,4,*c->originX,*c->originY);
    int active=0;
    for(int i=0;i<3;++i) {
        uint32_t w=c->options[c->slots[i]].words[0];uint32_t type=w&65535u,sub=w>>16;
        if(type==1 || (type==2 && (sub==4||sub==8||sub==10||sub==11||sub==12||sub==13))) active=1;
    }
    if(!active) {for(int i=0;i<36;++i)c->resourceGoals[i]=0;return;}
    Text(c,44,213,Add(x,290),Add(y,400));
    int row=0; y=Add(y,29);
    for(int32_t i=0;i<36;++i) {
        switch(i){case 1:case 8:case 10:case 13:case 15:case 17:case 18:case 19:case 20:case 23:case 24:case 25:case 26:case 28:case 30:break;default:continue;}
        d->sprite(u,Add(*c->resourceImage,i),Add(x,350),Add(y,-4));
        d->sprite(u,Add(*c->resourceImage,i),Add(x,600),Add(y,-4));
        Text(c,23,i,Add(x,450),y);
        d->borderRect(u,1,c->buttons[row+3].rect,*c->focus==row+4,0,0);
        /* Native has two equivalent call sites; scenarioMode read only for non-28. */
        if(i!=28) (void)*c->scenarioMode;
        if(!c->resourceAllowed(c->user,i)) {Text(c,18,6,Add(x,385),y);c->resourceGoals[i]=0;}
        else {
            if(c->resourceGoals[i]>3200)c->resourceGoals[i]=3200;
            d->number(u,c->resourceGoals[i],'@',c->resourceSuffix,Add(x,385),y,*c->normalFont,0,*c->originX,*c->originY);
        }
        ++row; y=Add(y,25);
    }
}
