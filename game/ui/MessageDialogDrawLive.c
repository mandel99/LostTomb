#include "ui/MessageDialogDrawLive.h"
#include "scenario/PlayerRecord.h"
#include "events/EventQueries.h"
#include "ui/MessageIds.h"
#include "events/EventActions.h"
#include "city/MoodCauseIds.h"
#include "ui/CityMessageRecord.h"
_Static_assert(sizeof(ScenarioEvent)==124,"event stride");
_Static_assert(sizeof(EmpireCityRecord)==106,"city stride");
_Static_assert(offsetof(ScenarioEvent,state)==0x30,"event state");
static int32_t A(int32_t x,int32_t y){return (int32_t)((uint32_t)x+(uint32_t)y);}
static int32_t S(int32_t x,int32_t y){return (int32_t)((uint32_t)x-(uint32_t)y);}
static int32_t M(int32_t x,int32_t y){return (int32_t)((uint32_t)x*(uint32_t)y);}
static DialogLayoutRecord *Layout(const MessageDialogDrawLiveState *c){return &c->layouts[*c->layoutId];}
static const CityMessageRecord *Message(const MessageDialogDrawLiveState *c){return &c->messages[*c->selectedMessage];}
static void Rich(const MessageDialogDrawLiveState *c,const uint8_t *body,int dy,int calculate){const MessageDialogDrawOperations *o=c->ops;o->rich(o->user,body,A(*c->bodyX,8),A(*c->bodyY,dy),S(M(*c->bodyWidth,16),16),calculate,0);}
static void Text(const MessageDialogDrawLiveState *c,int group,int entry,int x,int y){c->ops->text(c->ops->user,group,entry,x,y,*c->fontB,0);}
static void Number(const MessageDialogDrawLiveState *c,int value,const char *suffix,int x,int y){c->ops->number(c->ops->user,value,'@',suffix,x,y,*c->fontB,0);}
static void ExtendImage(const MessageDialogDrawLiveState *c,int dy){int32_t bottom=A(A(A(*c->y,dy),*c->lastImageHeight),8);if(bottom>*c->bodyY)*c->bodyY=bottom;}
/* 004C6C4C and 004C6C60 are identical selectors. Zero selects the direct branch. */
static const uint8_t resourceSelector[12]={0,0,0,1,1,1,0,1,1,1,1,0};
static int Special(int r){return r>=24&&r<=35&&!resourceSelector[r-24];}
static void RequestDetail(const MessageDialogDrawLiveState *c){
    const MessageDialogDrawOperations *o=c->ops;
    int32_t id=*c->parameter;
    if(Layout(c)->subtype!=MessageSubtypeRequest||id<0||id>=*c->eventCount)return;
    const ScenarioEvent *event=&c->events[id];
    const CityMessageRecord *msg=Message(c);
    int32_t quantity=msg->phrases[MessagePhraseAmount],r=msg->phrases[MessagePhraseItem],reward=msg->phrases[MessagePhraseMonthsToComply];
    if(r==37)return;
    *c->textWidth=0;
    if(!Special(r)&&r!=28&&r!=10&&r!=36)quantity=M(quantity,100);
    o->image(o->user,A(*c->resourceBase,r==36?21:r),A(*c->bodyX,8),A(A(*c->bodyY,*c->textHeight),81));
    Number(c,quantity,c->suffixGeneral,A(*c->bodyX,20),A(A(*c->bodyY,*c->textHeight),86));
    /* Native plural offset is initially zero, and set by the second selector. */
    int32_t plural=Special(r)||((r==28||r==10)&&quantity>1)?54:0;
    Text(c,23,A(r,plural),A(A(*c->bodyX,*c->textWidth),20),A(A(*c->bodyY,*c->textHeight),86));
    if(event->type==EventRequest&&event->state<RequestDispatched){
        *c->textWidth=0;
        o->amount(o->user,8,4,reward,A(*c->bodyX,220),A(A(*c->bodyY,*c->textHeight),86),*c->fontB,0);
        Text(c,12,2,A(A(*c->bodyX,*c->textWidth),220),A(A(*c->bodyY,*c->textHeight),86));
    }
}
void MessageDialogDrawLive(const MessageDialogDrawLiveState *c){
    const MessageDialogDrawOperations *o=c->ops;void *u=o->user;
    DialogLayoutRecord *l=Layout(c);
    const uint8_t *body=c->languageData+l->bodyOffset,*title=c->languageData+l->titleOffset,*subtitle=c->languageData+l->subtitleOffset;
    char bodybuf[1000],titlebuf[200],subbuf[200];
    if(*c->hasPhrases){
        int32_t id=Message(c)->phrases[MessagePhraseBody];
        if(id>=0){o->format(u,id,bodybuf,1000);body=(const uint8_t *)bodybuf;}
        id=Message(c)->phrases[MessagePhraseTitle];
        if(id>=0){o->format(u,id,titlebuf,200);title=(const uint8_t *)titlebuf;}
        id=Message(c)->phrases[MessagePhraseSubtitle];
        if(id>=0){o->format(u,id,subbuf,200);subtitle=(const uint8_t *)subbuf;}
    }
    *c->activeFontA=*c->fontA;*c->activeFontB=*c->fontB;
    l=Layout(c);*c->x=A(l->x,*c->originX);*c->y=A(l->y,*c->originY);
    if(!*c->suppressBackground){o->city(u);if(*c->redraw==1)o->sidebar(u);}
    *c->padding=48;l=Layout(c);if(l->type)*c->padding=32;
    *c->bodyX=A(*c->x,16);o->panel(u,*c->x,*c->y,l->width,l->height);
    l=Layout(c);
    if(!l->titleX){o->centered(u,title,*c->x,A(*c->y,l->subtype==MessageSubtypeTutorial?l->titleY:14),M(l->width,16),*c->fontTitle,0);*c->bodyY=A(*c->y,48);}
    else{o->raw(u,title,A(*c->x,l->titleX),A(*c->y,l->titleY),*c->fontTitle,0);*c->bodyY=A(*c->y,32);}
    l=Layout(c);
    if(l->image){
        if(!*c->layoutId){
            l->imageX=16;l->imageY=16;
            int alt=*c->specialImageMode==2;
            o->image(u,alt?*c->specialImageAlt:*c->specialImage,A(*c->x,16),A(*c->y,16));
            if(alt){l=Layout(c);o->pattern(u,A(A(*c->x,l->imageX),30),A(A(*c->y,l->imageY),40),2,1);}
        }else{o->image(u,A(l->image<1000?*c->imageBase:*c->imageBaseAlt,l->image-(l->image<1000?1:1001)),A(*c->x,l->imageX),A(*c->y,l->imageY));}
        ExtendImage(c,Layout(c)->imageY);
    }
    l=Layout(c);
    if(l->secondImage){o->image(u,A(*c->imageBase,l->secondImage-1),A(*c->x,l->secondImageX),A(*c->y,l->secondImageY));ExtendImage(c,Layout(c)->secondImageY);}
    l=Layout(c);
    if(l->subtitleX){
        *c->textHeight=0;*c->subtitleWidth=S(S(M(l->width,16),l->subtitleX),16);
        o->wrapped(u,subtitle,A(*c->x,l->subtitleX),A(*c->y,l->subtitleY),*c->subtitleWidth,*c->fontSubtitle,0);
        int32_t bottom=A(A(*c->y,Layout(c)->subtitleY),*c->textHeight);
        if(bottom>*c->bodyY)*c->bodyY=A(bottom,4);
    }
    if(!*c->lineCount){
        int32_t available=S(Layout(c)->height,A(S(*c->bodyY,*c->y),*c->padding)/16);
        *c->scrollUpVisible=1;*c->scrollDownVisible=1;
        *c->bodyHeight=S(available,1);*c->visibleLines=S(available,2);*c->bodyWidth=Layout(c)->width-4;
        Rich(c,body,6,1);
        if(*c->lineCount>*c->visibleLines)*c->scroll=S(*c->lineCount,*c->visibleLines);
        else{*c->scroll=0;*c->scrollUpVisible=0;*c->scrollDownVisible=0;*c->bodyWidth=Layout(c)->width-2;}
        *c->redraw=1;
    }
    if(*c->lineCount>*c->visibleLines)o->inner(u,A(A(*c->x,M(Layout(c)->width,16)),-46),A(*c->bodyY,26),2,S(*c->bodyHeight,2));
    if(*c->showVideo){l=Layout(c);o->fill(u,A(*c->x,l->videoX),A(*c->y,l->videoY),200,200,0xf800);}
    o->inner(u,*c->bodyX,*c->bodyY,*c->bodyWidth,*c->bodyHeight);
    *c->clipRight=A(A(*c->bodyX,M(*c->bodyWidth,16)),-3);*c->clipLeft=A(*c->bodyX,3);
    *c->clipTop=A(*c->bodyY,3);*c->clipBottom=A(A(*c->bodyY,M(*c->bodyHeight,16)),-3);
    o->resetLinks(u);
    if(Layout(c)->type!=MessageTypeMessage)Rich(c,body,6,0);
    else{
        if(Layout(c)->subtype!=MessageSubtypeTutorial){
            *c->textWidth=0;Text(c,25,*c->month,A(*c->bodyX,10),A(*c->bodyY,6));
            o->year(u,0,*c->year,A(A(*c->bodyX,*c->textWidth),12),A(*c->bodyY,6),*c->fontB,0);
            if(Layout(c)->subtype==MessageSubtypeDisaster&&*c->parameter){
                if(*c->layoutId==251)o->amount(u,8,0,*c->parameter,A(*c->x,240),A(*c->bodyY,6),*c->fontB,0);
                else Text(c,41,*c->parameter,A(*c->x,240),A(*c->bodyY,6));
            }else{
                Text(c,63,5,A(A(*c->bodyX,*c->textWidth),80),A(*c->bodyY,6));
                int32_t xx=A(A(*c->bodyX,*c->textWidth),80),yy=A(*c->bodyY,6),font=*c->fontB;
                const uint8_t *name=o->playerName(u);o->raw(u,name,xx,yy,font,0);
            }
        }
        *c->textHeight=0;
        switch(Layout(c)->subtype){
        case MessageSubtypeDisaster:case MessageSubtypeInvasion:Text(c,12,1,A(*c->x,100),A(*c->bodyY,44));Rich(c,body,86,0);break;
        case MessageSubtypeEmigration:{int32_t v=(c->players+*c->currentPlayer)->sentimentLowMoodCause;if(v>=1&&v<=LowMoodCauseSlums)Text(c,12,v+2,A(*c->x,64),A(*c->bodyY,44));Rich(c,body,86,0);break;}
        case MessageSubtypeTutorial:Rich(c,body,6,0);break;
        case MessageSubtypeDemandChange:case MessageSubtypePriceChange:{int subtype=Layout(c)->subtype;
            /* 0047D350 is XOR EAX,EAX; RET. */
            o->image(u,A(*c->resourceBase,*c->resource),A(*c->x,64),A(*c->bodyY,40));
            if(subtype==MessageSubtypeDemandChange)Text(c,*c->alternateNames?21:195,c->cities[*c->parameter].nameId,A(*c->x,100),A(*c->bodyY,44));
            else Number(c,*c->parameter,c->suffixQuantity,A(*c->x,100),A(*c->bodyY,44));
            Rich(c,body,86,0);break;}
        default:Rich(c,body,56,0);break;
        }
        RequestDetail(c);o->requestButtons(u);
    }
    *c->clipRight=*c->screenWidth;*c->clipLeft=0;*c->clipTop=0;*c->clipBottom=*c->screenHeight;o->finish(u);
}
